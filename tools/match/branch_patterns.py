"""Simplify SDCC comparisons and branch trampolines before assembly.

Only numeric compiler-local labels are eligible. A label with any other
reference (including a data/address reference or another function reusing the
same number) is retained. This is opt-in reconstructed code generation.
"""
import re

from a_reloads import _instructions, _local_definitions, _stack_offset, _stack_slot


def _byte_abi_paths(source, lines, code, ops, targets, defined):
    """Find terminal byte returns and single-byte calls in one native C function."""
    returns, calls = set(), set()
    source = re.sub(r'^#line \d+ "unit\.c"$', '', source, flags=re.M)
    head, _, body = source.partition('{')
    *declarations, signature = head.split(';')
    caller = re.fullmatch(r'unsigned char (\w+)\(void\) nonbanked', ' '.join(signature.split()))
    if (not caller or not body or re.search(r"""[#'"/\\]|\b_*asm_*\b""", source)
            or re.search(r'\b(?:extern|nonbanked|banked)\b', body)):
        return returns, calls
    name = caller[1]
    bounds = [f'___{name}_start:', f'_{name}:', f'___{name}_end:']
    if [op for op in ops if ':' in op and not re.fullmatch(r'[0-9]+\$:', op)] != bounds:
        return returns, calls
    start, end = ops.index(bounds[1]), ops.index(bounds[2])
    if (ops[start - 1] != bounds[0] or end < start + 7 or ops[start + 1] != 'push bc'
            or ops[end - 2:end] != ['pop bc', 'ret']):
        return returns, calls
    frame = re.fullmatch(r'lda sp,-([1-9][0-9]{0,2})\(sp\)', ops[start + 2])
    if not frame or int(frame[1]) > 127 or ops[end - 3] != f'lda sp,{frame[1]}(sp)':
        return returns, calls
    exit_label = ops[end - 4][:-1]
    if targets.get(exit_label) != end - 4:
        return returns, calls

    # gbz80 returns a byte in E. The matched epilogue restores BC and SP,
    # and the caller has no claim on A, F, HL or the high result byte D.
    for i in range(start + 3, end - 4):
        if (re.fullmatch(r'ld e,#0x[\da-fA-F]{2}', ops[i])
                and (i + 1 == end - 4 or ops[i + 1] == 'jp ' + exit_label)):
            returns.add(i)

    # SDCC 2.2.1 passes arguments on the stack. INC SP drops F, then CALL
    # overwrites that byte with its return address. Require fresh flags and
    # HL immediately on return even if the callee preserves both.
    for i in range(start + 3, end - 5):
        if (not re.fullmatch(r'ld a,#0x[\da-fA-F]{2}', ops[i])
                or ops[i + 1:i + 3] != ['push af', 'inc sp']
                or ops[i + 4] != 'lda sp,1(sp)'
                or not re.fullmatch(r'ld hl,#(?:0x[\da-fA-F]{4}|_\w+(?: \+ 0)?)', ops[i + 5])):
            continue
        call = re.fullmatch(r'call _(\w+)', ops[i + 3])
        if (not call or lines[code[i + 3][0] - 1].strip() != '; genCall'
                or '.globl _' + call[1] not in ops[:start] or '_' + call[1] in defined):
            continue
        decls = [' '.join(d.split()) for d in declarations if re.search(rf'\b{call[1]}\b', d)]
        if len(decls) == 1 and re.fullmatch(
                rf'extern void {call[1]}\(unsigned char \w+\) nonbanked', decls[0]):
            calls.add(i)
    return returns, calls


def _stack_init_overwrites(ops, start, targets, returns):
    """After a stack initialization, prove DE dead on both edges of a loop test."""
    if start + 7 >= len(ops) or not _stack_slot(ops[start]):
        return False
    store, label, address, load, test, branch = ops[start + 1:start + 7]
    # The first LDA replaces HL and flags. The loop head reloads the
    # address and A independently of any other entry to the label.
    if (not re.fullmatch(r'ld \(hl\),#0x[\da-fA-F]{2}', store)
            or targets.get(label[:-1]) != start + 2 or address != ops[start]
            or load != 'ld a,(hl)' or not re.fullmatch(r'cp (?:a,)?#0x[\da-fA-F]{2}', test)):
        return False
    jump = re.fullmatch(r'jp (?:n?c|n?z),\s*([0-9]+\$)', branch)
    if not jump or jump[1] not in targets or targets[jump[1]] + 1 not in returns:
        return False
    # On fallthrough allow only operations independent of DE up to a
    # complete word reload. Neither half may escape before its overwrite.
    for i in range(start + 7, len(ops)):
        if ops[i:i + 3] == ['ld e,(hl)', 'inc hl', 'ld d,(hl)']:
            return True
        if not re.fullmatch(r'(?:dec|inc) hl|ld \(hl\+?\),(?:a|#0x[\da-fA-F]{2})'
                            r'|ld hl,#_\w+(?: \+ 0)?', ops[i]):
            return False
    return False


def _overwrites_comparison(ops, start, memory):
    """Require full overwrites before any possible use on this straight-line path."""
    pending = {'a', 'hl', 'flags'}
    if memory:
        pending.add('de')
    for i in range(start, len(ops)):
        op = ops[i]
        if op == 'xor a,a':
            pending.difference_update(('a', 'flags'))
        elif _stack_slot(op):
            # LD HL,SP+e8 clears Z/N and recomputes H/C from SP and e8.
            pending.difference_update(('hl', 'flags'))
        elif op == 'ld a,(hl)' and 'hl' not in pending:
            pending.discard('a')
        elif load := re.fullmatch(r'ld (hl|de),#(?:0x[0-9a-fA-F]{4}|_\w+(?: \+ 0)?)', op):
            pending.discard(load[1])
        elif re.fullmatch(r'ld a,#0x[0-9a-fA-F]{2}', op):
            pending.discard('a')
        else:
            return False
        if not pending:
            return True
    return False


def _scratch_dead(ops, start, targets, calls, void_return):
    """Check both successors of a word test, including small switch/shift loops.

    Track scratch values that can still differ (z for zero, f for the
    remaining flags). BC is unchanged. A native stack call consumes no
    AF, DE or HL input and ends their live ranges.
    """
    todo = [(start, frozenset('afzdehl'))]
    seen = set()
    while todo:
        i, live = todo.pop()
        if not live or (i, live) in seen:
            continue
        if i >= len(ops) or len(seen) >= 128:
            return False
        seen.add((i, live))
        op = ops[i]
        if i in calls or (op == 'ret' and void_return):
            continue
        if op.endswith(':') and targets.get(op[:-1]) == i:
            pass
        elif jump := re.fullmatch(r'j[pr] (?:(n?[cz]),\s*)?(\d+\$)', op):
            flag = 'z' if jump[1] and jump[1].endswith('z') else 'f'
            if jump[2] not in targets or (jump[1] and flag in live):
                return False
            todo.append((targets[jump[2]], live))
            if not jump[1]:
                continue
        elif _stack_slot(op):
            live = live.difference('hlfz')
        elif op == 'xor a,a':
            live = live.difference('afz')
        elif op == 'push af' and ops[i + 1:i + 2] == ['inc sp']:
            # Only the high byte is passed. The abandoned flags byte
            # is outside the live stack.
            if 'a' in live:
                return False
            i += 1
        elif op in ('push bc', 'pop bc', 'inc bc') or re.fullmatch(r'lda sp,\d+\(sp\)', op):
            pass
        elif op in ('push hl', 'inc hl', 'dec hl'):
            if live.intersection('hl'):
                return False
        elif load := re.fullmatch(r'ld ([abcdehl]|hl|bc|\(hl\+?\)),(.+)', op):
            dest, src = load.groups()
            if not re.fullmatch(r'#[\w +]+|[abcdehl]|\(hl\+?\)', src):
                return False
            reads = ('' if src.startswith('#') else src) + (dest if '(' in dest else '')
            if live.intersection(reads):
                return False
            if '(' not in dest:
                live = live.difference(dest)
        elif re.fullmatch(r'(?:add|sub|cp|or) (?:a,)?(?:[abc]|\(hl\)|#0x\w+)', op):
            if 'a' in live or ('(hl)' in op and live.intersection('hl')):
                return False
            live = live.difference('fz')
        elif op == 'dec a' or re.fullmatch(r'bit [0-7],a', op):
            if 'a' in live:
                return False
            live = live.difference('z')
        elif op == 'add hl,de':
            if live.intersection('hlde'):
                return False
            live = live.difference('f')
        elif op in ('adc a,#0x00', 'sbc a,b', 'sbc a,(hl)', 'rr (hl)'):
            if live.intersection('af') or ('(hl)' in op and live.intersection('hl')):
                return False
        else:
            return False
        todo.append((i + 1, live))
    return True


def _native_memory_limits(assembly, symbols, source):
    """Lower native unsigned genCmpGt, repairing SDCC's cached HL address.

    gbz80 allocates BC to general temporaries. DE is scratch here only
    when the following paths prove it. Lower the C comparison itself:
    LD HL,SP+offset can change carry before SDCC's first SBC if the
    stack crosses a page. ADD tests word > limit independently of SP.
    """
    if not source or re.search(r'\b_*(?:asm|naked|banked|interrupt)_*\b', source):
        return assembly
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    ops = [op for _, op in code]
    defined = _local_definitions(code)
    targets = {}
    numbers = set()
    for i, op in enumerate(ops):
        if label := re.match(r'(\d+)\$\s*:', op):
            number = int(label[1])
            if number in numbers or op != label[1] + '$:':
                return assembly
            numbers.add(number)
            targets[op[:-1]] = i
    functions = re.findall(r'\b(void|unsigned\s+(?:char|int))\s+(\w+)\s*'
                           r'\([^;{}]*\)\s*nonbanked\s*\{', source)
    if len(functions) != 1:
        return assembly
    name = functions[0][1]
    bounds = [f'___{name}_start:', f'_{name}:', f'___{name}_end:']
    if [op for op in ops if ':' in op and op[:-1] not in targets] != bounds:
        return assembly
    void_return = functions[0][0] == 'void'
    externs = set(re.findall(r'\bextern\s+[\w\s]+?\s+(\w+)\s*\([^;{}]*\)\s*nonbanked\s*;', source))
    calls = {i for i, (line, op) in enumerate(code) if op.startswith('call _')
             and op[6:] in externs and op[5:] not in defined
             and lines[line - 1].strip() == '; genCall'}

    for i in range(1, len(ops) - 7):
        if ops[i] != 'xor a,a' or '; genCmpGt' not in [
                s.strip() for s in lines[code[i - 1][0] + 1:code[i][0]]]:
            continue
        low = re.fullmatch(r'ld a,#0x([\da-fA-F]{2})', ops[i + 1])
        setup = ops[i + 2]
        forwarded = setup == 'sbc a,(hl)'
        j = i + (2 if forwarded else 3)
        high = re.fullmatch(r'ld a,#0x([\da-fA-F]{2})', ops[j + 1])
        branch = re.fullmatch(r'jp n?c,\s*(\d+\$)', ops[j + 4])
        if (not low or not high or not branch or branch[1] not in targets
                or ops[j] != 'sbc a,(hl)' or ops[j + 2:j + 4] != ['inc hl', 'sbc a,(hl)']):
            continue
        reload = None
        if forwarded:
            # Word result spilled high first, followed by argument cleanup.
            # E still holds the low byte, and HL still points to it.
            if (i < 5 or not _stack_slot(ops[i - 5]) or ops[i - 4:i - 1] != [
                    'ld (hl),d', 'dec hl', 'ld (hl),e'] or 'volatile' in source):
                continue
            cleanup = re.fullmatch(r'lda sp,(\d+)\(sp\)', ops[i - 1])
            if not cleanup:
                continue
            slot = _stack_offset(ops[i - 5]) - 1 - int(cleanup[1])
            if slot < 0:
                continue
            reload = f'lda hl,{slot}(sp)'
        elif _stack_slot(setup, 2):
            reload = setup
        elif setup == 'dec hl':
            # Reach the low byte from a just-written stack high byte.
            high_slot = _stack_offset(ops[i - 2]) if i >= 2 else None
            stored_high = high_slot and high_slot <= 127 and ops[i - 1] == 'ld (hl),a'
            stored_pair = i >= 4 and _stack_slot(ops[i - 4], 2) and ops[i - 3:i] == [
                'ld (hl),c', 'inc hl', 'ld (hl),#0x00']
            if not (stored_high or stored_pair):
                continue
        elif fixed := re.fullmatch(r'ld hl,#(_\w+)(?: \+ 0)?', setup):
            addresses = {symbols[k] for k in (fixed[1], fixed[1][1:]) if k in symbols}
            if fixed[1] in defined or len(addresses) != 1 or not 0xc000 <= addresses.pop() < 0xcfff:
                continue
            reload = setup
        else:
            continue
        fall = j + 5
        repair = reload is not None and fall < len(ops) and ops[fall] == 'dec hl'
        # ADD destroys HL. If SDCC stepped back to the low byte,
        # evaluate liveness with a fresh address on that edge instead.
        if repair:
            ops[fall] = reload
        if not all(_scratch_dead(ops, pos, targets, calls, void_return)
                   for pos in (fall, targets[branch[1]] + 1)):
            if repair:
                ops[fall] = 'dec hl'
            continue
        if repair:
            lines[code[fall][0]] = '\t' + reload.replace(' ', '\t', 1) + '\n'
        complement = 0xffff - int(high[1] + low[1], 16)
        lines[code[i][0]] = lines[code[i + 1][0]] = lines[code[j + 1][0]] = ''
        lines[code[j][0]] = '' if forwarded else '\tld\te,(hl)\n'
        lines[code[j + 3][0]] = (f'\tld\td,(hl)\n\tld\thl,#0x{complement:04X}\n'
                               '\tadd\thl,de\n')
    return ''.join(lines)


def _guarded_update(ops, jump, target, targets, source):
    """A byte increment/decrement followed by a stack-ABI call and byte return.

    Both arms discard A, HL and flags. Restore the effective address on
    fallthrough before the update, with no extra read of the object.
    """
    if (jump < 8 or target != jump + 3 or target + 2 >= len(ops)
            or ops[jump-7:jump-5] != ['ld c,(hl)', 'ld b,#0x00']
            or not re.fullmatch(r'ld hl,#_\w+(?: \+ 0)?', ops[jump-8])
            or ops[jump+1] not in ('inc (hl)', 'dec (hl)')
            or not re.fullmatch(r'ld e,#0x[\da-fA-F]{2}', ops[target+1])):
        return False
    call = re.fullmatch(r'call _(\w+)', ops[jump+2])
    exit_jump = re.fullmatch(r'jp (\d+\$)', ops[target+2])
    if not call or not exit_jump or exit_jump[1] not in targets:
        return False
    end = targets[exit_jump[1]]
    if (end+3 >= len(ops) or not re.fullmatch(r'lda sp,\d+\(sp\)', ops[end+1])
            or ops[end+2:end+4] != ['pop bc', 'ret']):
        return False
    head = source.partition('{')[0]
    if (re.search(r'\b_*(asm|naked|interrupt)_*\b', source)
            or not re.search(rf'\bextern void {call[1]}\(void\) nonbanked;', head)):
        return False
    if 'typedef unsigned char byte;' in head:
        head = re.sub(r'\bbyte\b', 'unsigned char', head)
    return (bool(re.search(r'unsigned char \w+\(void\) nonbanked\s*$', head))
            and len(re.findall(r'\bnonbanked\s*\{', source)) == 1)


def fold_unsigned_word_limits(assembly: str, symbols: dict[str, int], source: str = '') -> str:
    """Use carry from word + ~limit for unsigned limit - word borrow tests."""
    assembly = _native_memory_limits(assembly, symbols, source)
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    ops = [op for _, op in code]
    defined = _local_definitions(code)
    labels = {}
    for i, op in enumerate(ops):
        if label := re.match(r'([0-9]+)\$\s*:', op):
            labels.setdefault(int(label[1]), []).append(i)
    targets = {ops[pos[0]][:-1]: pos[0] for pos in labels.values()
               if len(pos) == 1 and re.fullmatch(r'[0-9]+\$:', ops[pos[0]])}
    returns, calls = _byte_abi_paths(source, lines, code, ops, targets, defined)

    for i in range(len(ops) - 5):
        if ops[i] != 'xor a,a':
            continue
        low = re.fullmatch(r'ld a,#0x([0-9a-fA-F]{2})', ops[i + 1])
        if not low:
            continue
        setup = re.fullmatch(r'ld hl,#(_\w+)(?: \+ 0)?', ops[i + 2])
        if setup:
            # Keep both reads in order and restrict the entire word to
            # resolved fixed WRAM. Never infer addresses from local names.
            name = setup[1]
            addresses = {symbols[k] for k in (name, name[1:]) if k in symbols}
            if (name in defined or len(addresses) != 1 or not 0xc000 <= addresses.pop() < 0xcfff
                    or ops[i + 3] != 'sbc a,(hl)'
                    or ops[i + 5:i + 7] != ['inc hl', 'sbc a,(hl)']):
                continue
            high_load, jump, pair = i + 4, i + 7, 'de'
        else:
            pair = {'sbc a,c': 'bc', 'sbc a,e': 'de'}.get(ops[i + 2])
            if not pair or ops[i + 4] != f'sbc a,{pair[0]}':
                continue
            high_load, jump = i + 3, i + 5
        high = re.fullmatch(r'ld a,#0x([0-9a-fA-F]{2})', ops[high_load])
        if not high or jump >= len(ops):
            continue
        branch = re.fullmatch(r'jp n?c,\s*([0-9]+)\$', ops[jump])
        if not branch:
            continue
        target = targets.get(branch[1] + '$')
        if target is None:
            continue
        # SBC borrows iff word > limit, exactly when word + (65535-limit)
        # carries. Neither A nor HL nor the other flags are equivalent.
        restore = pair == 'bc' and _guarded_update(ops, jump, target, targets, source)
        if not restore and not all(_overwrites_comparison(ops, start, bool(setup))
                   or start in returns or (not setup and start in calls)
                   or (setup and returns and _stack_init_overwrites(ops, start, targets, returns))
                   for start in (jump + 1, target + 1)):
            continue
        if restore:
            lines[code[jump][0]] += lines[code[jump-8][0]]
        complement = 0xffff - int(high[1] + low[1], 16)
        if setup:
            lines[code[i][0]] = lines[code[i + 1][0]] = ''
            lines[code[i + 3][0]] = '\tld\te,(hl)\n'
            lines[code[high_load][0]] = ''
            lines[code[i + 6][0]] = '\tld\td,(hl)\n'
        else:
            for index, _ in code[i:jump]:
                lines[index] = ''
        lines[code[jump][0]] = (f'\tld\thl,#0x{complement:04X}\n\tadd\thl,{pair}\n'
                                + lines[code[jump][0]])
    return ''.join(lines)


def _low_byte_branch(instructions, position, trampoline):
    """Recognize two JP/JR NZ edges of one straight-line word comparison."""
    # The high byte is loaded into A, optionally advancing the HL operand.
    # Keep every load, increment and flag producer in place.
    if position < 4:
        return None
    # SDCC also reloads both high bytes through SP-relative addresses.
    # Only redirect the two NZ edges. Even the flag-setting LDAs stay put.
    if position >= 8:
        load, rhs, low_cp, edge, lhs_hi, reload, rhs_hi, high_cp = (
            op for _, op in instructions[position - 8:position])
        slot = r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)'
        low = re.fullmatch(slot, rhs)
        high = re.fullmatch(slot, lhs_hi)
        if (low and high and int(low[1]) < 127 and 0 < int(high[1]) < 128
                and rhs_hi == f'lda hl,{int(low[1]) + 1}(sp)'
                and load == reload == 'ld a,(hl)'
                and low_cp == high_cp and low_cp in ('cp (hl)', 'cp a,(hl)')
                and re.fullmatch(r'(?:jp|jr) nz,\s*' + re.escape(trampoline), edge)):
            return instructions[position - 5][0]
    high = position - 2
    if instructions[high][1] == 'inc hl':
        high -= 1
    if high < 2:
        return None
    compare = r'cp (?:a,\s*)?(?:\(hl\)|[bcdehl]|#0x[\da-fA-F]{2})'
    if not re.fullmatch(compare, instructions[high - 2][1]):
        return None
    if not re.fullmatch(r'ld a,\s*(?:[bcdehl]|#>_\w+|#0x[\da-fA-F]{2})',
                        instructions[high][1]):
        return None
    test = instructions[position - 1][1]
    if test not in ('or a', 'or a,a') and not re.fullmatch(compare, test):
        return None
    index, branch = instructions[high - 1]
    if re.fullmatch(r'(?:jp|jr) nz,\s*' + re.escape(trampoline), branch):
        return index
    return None


def fold_conditional_trampolines(assembly: str, *, relative_skips_only=False) -> str:
    lines = assembly.splitlines(keepends=True)
    while True:
        instructions = [(i, re.sub(r'\s+', ' ', line.split(';', 1)[0].strip()))
                        for i, line in enumerate(lines)
                        if line.split(';', 1)[0].strip()]
        text = '\n'.join(instruction for _, instruction in instructions)
        for position in range(len(instructions) - 4):
            window = instructions[position:position + 5]
            start = re.fullmatch(r'(?:jp|jr) (nz|z|nc|c),\s*(\d+\$)', window[0][1])
            skip = re.fullmatch(r'(?:jp|jr) (\d+\$)', window[1][1])
            target = re.fullmatch(r'jp (\d+\$)', window[3][1])
            if not (start and skip and target):
                continue
            if relative_skips_only and not window[1][1].startswith('jr '):
                continue
            condition, trampoline = start.groups()
            fallthrough, destination = skip.group(1), target.group(1)
            if len({name.lstrip('0') for name in (trampoline, fallthrough, destination)}) != 3:
                continue
            if window[2][1] != trampoline + ':' or window[4][1] != fallthrough + ':':
                continue
            # Numeric locals can also be referenced without zero padding.
            number = trampoline[:-1].lstrip('0') or '0'
            reference = rf'(?<![\w$])0*{number}\$(?![\w$])'
            count = len(re.findall(reference, text))
            if count == 3 and condition == 'nz':
                low = _low_byte_branch(instructions, position, trampoline)
                if low is None:
                    continue
                lines[low] = f'\tjp\tnz,{destination}\n'
            elif count != 2:
                continue
            lines[window[0][0]] = f'\tjp\t{condition},{destination}\n'
            for index, _ in window[1:4]:
                lines[index] = ''
            break
        else:
            return ''.join(lines)
