"""Conservative accumulator, stack and byte-register folds for SDCC assembly."""
from collections import Counter
import re


def _instructions(lines):
    return [(i, re.sub(r'\s+', ' ', line.split(';', 1)[0].strip()))
            for i, line in enumerate(lines) if line.split(';', 1)[0].strip()]


def _byte_overwritten(code, start, reg):
    """Prove B or C is rewritten before any read on the straight line ahead.

    Calls are to C functions under SDCC's stack-only ABI: they take nothing
    in registers. Any label, branch, return or mention of the pair stops the
    proof, as does anything not listed here.
    """
    for _, op in code[start:start + 24]:
        if re.fullmatch(rf'ld {reg},(?:[ade]|\(hl\)|#0x[0-9a-fA-F]{{2}})', op):
            return True
        if not re.fullmatch(
                r'ld hl,#0x[0-9a-fA-F]{4}|add hl,de|ld [adehl],[adehl]|lda hl,\d+\(sp\)'
                r'|ld \(hl\+?\),[ade]|ld a,\(hl\+?\)|ld [hl],\(hl\)|dec hl|inc hl|push hl'
                r'|ld a,#0x[0-9a-fA-F]{2}|push af|inc sp|call _\w+'
                r'|lda sp,\d+\(sp\)|add sp,#?\d+', op):
            return False
    return False


def fold_conditional_a_reloads(assembly: str, *, private_spills: bool = True) -> str:
    """Forward staged stack reads only for private, nonvolatile spills."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    # Use HL for base + zero-extended adjacent stack index. Reloading
    # the stack address restores HL and replaces all flags. C is assigned
    # the same byte, and B must be dead through the stack-only call.
    for pos, (_, op) in enumerate(code):
        slot = re.fullmatch(r'lda hl,(\d+)\(sp\)', op)
        if not slot or int(slot[1]) >= 127 or pos + 22 >= len(code):
            continue
        run = [v for _, v in code[pos:pos + 23]]
        base = re.fullmatch(r'ld a,#<(_\w+)', run[4])
        if (base and run[1:4] == ['ld (hl+),a', 'ld c,(hl)', 'ld b,#0x00']
                and run[5:19] == ['add a,c', 'ld e,a', f'ld a,#>{base[1]}',
                                  'adc a,b', 'ld d,a', 'ld a,(de)', 'ld c,a',
                                  'dec hl', 'ld a,(hl)', 'push af', 'inc sp',
                                  'ld a,c', 'push af', 'inc sp']
                and re.fullmatch(r'call _\w+', run[19])
                and re.fullmatch(r'lda sp,\d+\(sp\)', run[20])
                and re.fullmatch(r'ld c,#<_\w+', run[21])
                and re.fullmatch(r'ld b,#>_\w+', run[22])):
            replacement = ['ld (hl),a', f'ld de,#{base[1]} + 0', 'inc hl',
                           'ld l,(hl)', 'ld h,#0x00', 'add hl,de', 'ld e,l', 'ld d,h', '']
            for (i, _), new in zip(code[pos + 1:pos + 10], replacement):
                lines[i] = '\t' + new.replace(' ', '\t', 1) + '\n' if new else ''
            lines[code[pos + 12][0]] = lines[code[pos][0]]
    # Keep the masked result in both registers. The copy back cannot
    # affect flags, and the original test still runs even if the save is live.
    for mask, save, reload, test in zip(code, code[1:], code[2:], code[3:]):
        if (re.fullmatch(r'and a,#0x[0-9a-fA-F]{2}', mask[1])
                and (reg := re.fullmatch(r'ld ([bcde]),a', save[1]))
                and reload[1] == 'ld a,' + reg[1]
                and re.fullmatch(r'or a,a|cp (?:a,)?#0x[0-9a-fA-F]{2}', test[1])):
            lines[reload[0]] = ''

    # Only ordinary stack slots, never an unknown pointer or I/O read.
    # CP/BIT and conditional JP preserve A, HL and the slot on fallthrough.
    # SDCC may set up a pair with one word or two byte immediates.
    for pos, (_, op) in enumerate(code):
        stack = re.fullmatch(r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)', op)
        if not stack or int(stack[1]) > 127 or pos + 4 >= len(code):
            continue
        load = pos + 1
        # A spill followed by a copy or reload proves the same equality
        # as a load. Cleanup leaves HL absolute, but may discard the slot.
        if spill := re.fullmatch(r'ld \(hl\),([abcde])', code[load][1]):
            load += 1
            cleanup = re.fullmatch(
                r'lda sp,([1-9][0-9]{0,2})\(sp\)|add sp,#?([1-9][0-9]{0,2})', code[load][1])
            if cleanup:
                if int(cleanup[1] or cleanup[2]) > int(stack[1]):
                    continue
                load += 1
            # A signed byte may be staged through a second register.
            # Keep both copies (the temporary can be live on either edge).
            # Only the immediate BIT fallthrough rereads the unchanged slot.
            copy = re.fullmatch(rf'ld ([bcde]),(?:{spill[1]}|\(hl\))', code[load][1])
            if private_spills and copy and copy[1] != spill[1] and load + 4 < len(code):
                read, test, jump, reload = code[load + 1:load + 5]
                if (read[1] == 'ld a,' + copy[1]
                        and re.fullmatch(r'bit [0-7],\s*a', test[1])
                        and re.fullmatch(r'jp (?:nz|z),\s*[0-9]+\$', jump[1])
                        and reload[1] == 'ld a,(hl)'):
                    lines[reload[0]] = ''
                continue
            if code[load][1] not in ('ld a,(hl)', 'ld a,' + spill[1]):
                continue
        elif code[load][1] != 'ld a,(hl)':
            continue
        end = load + 3
        if (end >= len(code)
                or not re.fullmatch(r'cp (?:a,)?#0x[0-9a-fA-F]{2}|bit [0-7],\s*a', code[load + 1][1])
                or not re.fullmatch(r'jp (?:nz|z|nc|c),\s*\d+\$', code[load + 2][1])):
            continue
        if re.fullmatch(r'ld (?:bc|de),#(?:_\w+(?: \+ 0)?|0x[0-9a-fA-F]{4})', code[end][1]):
            end += 1
        elif end + 2 < len(code) and all(
                re.fullmatch(r'ld [bcde],#(?:0x[\da-fA-F]{2}|[<>]_\w+)', step)
                for _, step in code[end:end + 2]):
            end += 2
        if end < len(code):
            index, use = code[end]
            if use == 'ld a,(hl)':
                lines[index] = ''
            elif use == 'ld l,(hl)':
                lines[index] = '\tld\tl,a\n'
            elif dest := re.fullmatch(r'ld ([bcde]),\(hl\)', use):
                # For a direct read, target only a zero-extended index.
                # Keep both pair assignments and the original allocation.
                high = {'c': 'b', 'e': 'd'}.get(dest[1])
                if spill or (high and end + 1 < len(code)
                             and code[end + 1][1] == f'ld {high},#0x00'):
                    lines[index] = f'\tld\t{dest[1]},a\n'
                elif (dest[1] in 'bc' and end + 2 < len(code)
                      and code[end + 1][1] == 'ld e,' + dest[1]
                      and code[end + 2][1] == 'ld d,#0x00'
                      and _byte_overwritten(code, end + 3, dest[1])):
                    # The byte was staged through B or C only to be widened
                    # into DE. With the stage overwritten before any use,
                    # A (still the compared byte) feeds the index directly.
                    lines[index] = ''
                    lines[code[end + 1][0]] = '\tld\te,a\n'

    # A copy through a temporary also leaves the original byte in A.
    # BIT only sets flags. Keep both copies and the branch for the taken path.
    for pos, (index, op) in enumerate(code):
        if pos < 4 or not re.fullmatch(r'ld a,[bcdehl]', op):
            continue
        save, load, test, jump = code[pos - 4:pos]
        if (re.fullmatch(rf'ld [bcdehl],{op[-1]}', save[1])
                and load[1] == 'ld a,' + save[1][3]
                and re.fullmatch(r'bit [0-7],\s*a', test[1])
                and re.fullmatch(r'jp (?:nz|z),\s*\d+\$', jump[1])):
            lines[index] = ''

    # Match the original stream: even a removed masked LD A,C proves
    # A == C at OR, and each deleted fallthrough copy proves the next.
    occurrences = Counter(int(n) for _, op in code for n in re.findall(r'(\d+)\$', op))
    for pos in range(len(code) - 3):
        copy, test, jump = code[pos:pos + 3]
        if not re.fullmatch(r'ld a,[bcdehl]|ld [bcde],a', copy[1]):
            continue
        if test[1] != 'or a,a' and not re.fullmatch(r'cp (?:a,)?#\S+', test[1]):
            continue
        if not re.fullmatch(r'jp (nz|z|nc|c),\s*\d+\$', jump[1]):
            continue
        i = pos + 3
        if label := re.fullmatch(r'(\d+)\$:', code[i][1]):
            if occurrences[int(label[1])] != 1:
                continue
            i += 1
        reg = copy[1][-1] if copy[1].startswith('ld a,') else copy[1][3]
        # Loading a pointer into DE changes HL, DE and flags, but neither
        # A nor BC. Keep the complete setup, including both memory reads.
        if (reg in 'bc' and i + 4 < len(code)
                and re.fullmatch(r'lda hl,\d+\(sp\)', code[i][1])
                and [op for _, op in code[i + 1:i + 4]] == ['ld e,(hl)', 'inc hl', 'ld d,(hl)']):
            i += 4
        if i < len(code) and code[i][1] == 'ld a,' + reg:
            lines[code[i][0]] = ''
    return ''.join(lines)


def fold_local_reloads(assembly: str) -> str:
    """Track equal byte registers through copies and ordinary stack spills only."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    # A store through DE changes neither DE nor flags. Require the same
    # fixed symbol or word literal, excluding location-relative expressions.
    for load, store, reload in zip(code, code[1:], code[2:]):
        if (load[1] == reload[1] and store[1] == 'ld (de),a'
                and re.fullmatch(r'ld de,#(?:_\w+(?: \+ 0)?|0x[0-9a-fA-F]{4})', load[1])):
            lines[reload[0]] = ''

    # LDH stores A and neither HL setup nor PUSH HL changes A or flags.
    # Match identical numeric bytes only, never relocatable expressions.
    for load, write, setup, push, reload in zip(
            code, code[1:], code[2:], code[3:], code[4:]):
        if (load[1] == reload[1] and re.fullmatch(r'ld a,#0x[0-9a-fA-F]{2}', load[1])
                and re.fullmatch(r'ldh \(_\w+\+0\),a', write[1])
                and re.fullmatch(r'ld hl,#_\w+ \+ 0', setup[1]) and push[1] == 'push hl'):
            lines[reload[0]] = ''

    # C is overwritten before any other use. Preserve the single memory read.
    code = _instructions(lines)
    for first, second, mask, save in zip(code, code[1:], code[2:], code[3:]):
        if (first[1] == 'ld c,(hl)' and second[1] == 'ld a,c'
                and re.fullmatch(r'and a,#\w+', mask[1]) and save[1] == 'ld c,a'):
            lines[first[0]] = '\tld\ta,(hl)\n'
            lines[second[0]] = ''
    # A byte literal survives pointer arithmetic on HL. Whitelist the
    # instructions that leave the saved register intact, including flags-only
    # effects on the other operands. Unknown instructions end the proof.
    literals = {}
    for index, op in _instructions(lines):
        literal = re.fullmatch(r'ld ([bcde]),(#0x[0-9a-fA-F]{2})', op)
        if literal:
            reg, value = literal.groups()
            if literals.get(reg) == value:
                lines[index] = ''
            literals[reg] = value
        elif re.fullmatch(r'ld [bcde],(?:[ahl]|\(hl\+?\))', op):
            literals.pop(op[3], None)
        elif not re.fullmatch(
                r'lda hl,\d+\(sp\)|ld hl,#_\w+ \+ 0|add hl,(?:bc|de)|add a,a'
                r'|(?:inc|dec) hl|ld [ahl],(?:[ahl]|\(hl\+?\))|ld \(hl\+?\),[abcde]', op):
            literals.clear()

    equal = {}
    slot = stored = None
    for i, line in enumerate(lines):
        op = re.sub(r'\s+', ' ', line.split(';', 1)[0].strip())
        if not op:
            continue
        copy = re.fullmatch(r'ld ([abcde]),([abcde])', op)
        if copy:
            dst, src = copy.groups()
            value = equal.setdefault(src, object())
            if equal.get(dst) is value:
                lines[i] = ''
            equal[dst] = value
        elif address := re.fullmatch(r'lda hl,(\d+)\(sp\)', op):
            offset = int(address[1])
            if offset != slot:
                slot, stored = offset if offset < 128 else None, None
        elif op == 'dec hl' and slot:
            slot -= 1
            stored = None
        elif re.fullmatch(r'ld \(hl\),[abcde]', op):
            stored = equal.setdefault(op[-1], object()) if slot is not None else None
        elif op in ('ld (de),a', 'ld (bc),a'):
            stored = None
        elif stored is not None and re.fullmatch(r'ld [abcde],\(hl\)', op):
            if equal.get(op[3]) is stored:
                lines[i] = ''
            elif equal.get('e') is stored:
                lines[i] = f'\tld\t{op[3]},e\n'
            equal[op[3]] = stored
        else:
            # Keep the absolute HL address only for a surviving local slot.
            cleanup = re.fullmatch(r'(?:lda sp,(\d+)\(sp\)|add sp,#?(\d+))', op)
            if cleanup:
                amount = int(cleanup[1] or cleanup[2])
                if slot is not None and amount <= slot:
                    slot -= amount
                    continue
            else:
                equal.clear()
            slot = stored = None
    code = _instructions(lines)
    # Run after copy forwarding: removing LD A,B can expose a dead
    # LD B,A. Require a definite overwrite, never just the end of a block.
    # Only cross instructions whose operands cannot read the saved register.
    for pos, (index, op) in enumerate(code):
        if op not in ('ld b,a', 'ld c,a'):
            continue
        register = op[3]
        other = 'c' if register == 'b' else 'b'
        for _, following in code[pos + 1:pos + 10]:
            if re.fullmatch(rf'ld {register},(?:#\w+|a|\(hl\))', following):
                lines[index] = ''
                break
            if not re.fullmatch(
                    rf'ld a,{other}|ld {other},\(hl\)|and a,#\w+|lda hl,\d+\(sp\)'
                    r'|ld hl,#(?:_\w+(?: \+ 0)?|0x[0-9a-fA-F]{4})|sub a,\(hl\)|ld \(de\),a'
                    r'|ld \(hl\+?\),(?:a|#\w+)', following):
                break
    code = _instructions(lines)
    # Forwarding above can expose a dead shift-count save. INC A reads
    # neither B nor C and the immediate load kills the saved byte.
    for save, step, overwrite in zip(code, code[1:], code[2:]):
        if (save[1] in ('ld b,a', 'ld c,a') and step[1] == 'inc a'
                and re.fullmatch(rf'ld {save[1][3]},#0x[0-9a-fA-F]{{2}}', overwrite[1])):
            lines[save[0]] = ''
    # The immediate operation consumes A alone and its result replaces C.
    for save, operation, overwrite in zip(code, code[1:], code[2:]):
        if (save[1] == overwrite[1] == 'ld c,a'
                and re.fullmatch(r'or a,#\w+', operation[1])):
            lines[save[0]] = ''
    code = _instructions(lines)
    # Unsigned switch guard. Stack cleanup and the comparison preserve C
    # and E. Only the fallthrough executes the flag-neutral copy back.
    for pos, (_, op) in enumerate(code):
        if op != 'ld c,e' or pos + 6 >= len(code):
            continue
        cleanup, clear, bound, compare, branch, reload = code[pos + 1:pos + 7]
        if (re.fullmatch(r'lda sp,[1-9][0-9]{0,2}\(sp\)', cleanup[1])
                and clear[1] == 'xor a,a'
                and re.fullmatch(r'ld a,#0x[0-9a-fA-F]{2}', bound[1])
                and compare[1] == 'sbc a,c'
                and re.fullmatch(r'jp c,\s*\d+\$', branch[1])
                and reload[1] == 'ld e,c'):
            lines[reload[0]] = ''

    # Address calculations may set carry for a following SBC. Preserve
    # them all: only the flag-neutral immediate reload is redundant.
    zero = False
    for pos, (index, op) in enumerate(code):
        if op in ('ld a,#0x00', 'ld a,#0'):
            if zero:
                lines[index] = ''
            zero = True
        elif not re.fullmatch(
                r'lda hl,[0-9]{1,3}\(sp\)|ld (?:hl|de),#(?:_\w+(?: \+ 0)?|0x[\da-fA-F]{4})'
                r'|ld \(de\),a|ld l,\(hl\)|ld h,#0x00'
                r'|ld [dehl],[bcdehl]|add hl,(?:bc|de)|(?:inc|dec) hl', op):
            zero = op == 'xor a,a'

        # Pointer setup can change HL, DE and flags, but preserves A
        # and its BC copy. Keep all memory accesses in their original order.
        copy = re.fullmatch(r'ld (?:([bc]),a|a,([bc]))', op)
        if copy:
            reg = copy[1] or copy[2]
            other = 'c' if reg == 'b' else 'b'
            for (at, step), (_, use) in zip(code[pos + 1:pos + 9], code[pos + 2:pos + 10]):
                if step == f'ld a,{reg}' and use in ('push af', 'ld (de),a'):
                    # Keep the copy back for indirect byte transfers
                    # through a DE pointer recovered by walking HL back.
                    if (copy[1] and pos and code[pos - 1][1] == 'ld a,(de)'
                            and use == 'ld (de),a'
                            and [op for _, op in code[pos + 1:pos + 6]] == [
                                'dec hl', 'ld e,(hl)', 'inc hl', 'ld d,(hl)', step]):
                        break
                    lines[at] = ''
                    break
                if not re.fullmatch(
                        rf'ld [de{other}],\(hl\+?\)'
                        r'|lda hl,\d+\(sp\)|ld hl,#_\w+(?: \+ 0)?|inc hl|dec hl|ld \(de\),a', step):
                    break
    return ''.join(lines)


def _stack_spills(code):
    """Yield stores through HL into private nonvolatile SDCC stack slots."""
    slot = None
    for pos, (_, op) in enumerate(code):
        if setup := re.fullmatch(r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)', op):
            slot = int(setup[1])
        elif slot is not None and op in ('inc hl', 'ld a,(hl+)'):
            slot += 1
        elif slot is not None and re.fullmatch(r'ld \(hl\),[abcde]', op):
            if slot < 128:
                yield pos, slot, op[-1]
        elif op not in ('ld a,(hl)', 'add a,(hl)'):
            slot = None


def fold_cleanup_reloads(assembly: str) -> str:
    """Forward only spills surviving argument cleanup, keeping immediate reads."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    for pos, slot, holder in _stack_spills(code):
        i = pos + 1
        while i < len(code):
            step = re.fullmatch(
                r'lda sp,([1-9][0-9]{0,2})\(sp\)|add sp,#?([1-9][0-9]{0,2})', code[i][1])
            if not step:
                break
            # HL stays absolute. Positive adjustments must not free the slot.
            slot -= int(step[1] or step[2])
            i += 1
        if i == pos + 1 or slot < 0:
            continue
        # A rotate/mask and a byte copy may separate two reads. Stop on
        # any write to the holder, pointer change or unknown instruction.
        while i < len(code):
            at, op = code[i]
            if read := re.fullmatch(r'ld ([abcde]),\(hl\)', op):
                if read[1] != holder:
                    lines[at] = f'\tld\t{read[1]},{holder}\n'
            elif copy := re.fullmatch(r'ld ([abcde]),[abcde]', op):
                if copy[1] == holder:
                    break
            elif holder == 'a' or not re.fullmatch(r'rl a|and a,#0x[0-9a-fA-F]{2}', op):
                break
            i += 1
    return ''.join(lines)


def fold_stack_index_reloads(assembly: str) -> str:
    """Reuse a spilled A as the low index byte after loading a DE base."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    for pos, _, holder in _stack_spills(code):
        if holder != 'a' or pos + 2 >= len(code):
            continue
        # Immediate DE setup preserves A and HL. Both loads replace L only,
        # reading the old address before the write and leaving flags intact.
        setup, read = code[pos + 1:pos + 3]
        if (re.fullmatch(r'ld de,#(?:_\w+(?: \+ 0)?|0x[0-9a-fA-F]{4})', setup[1])
                and read[1] == 'ld l,(hl)'):
            lines[read[0]] = '\tld\tl,a\n'
    return ''.join(lines)


def _indirect_spill(code, test):
    """An indirect byte copied straight to the stack before XOR / OR (HL)."""
    return (test >= 3 and code[test - 3][1] in ('ld a,(bc)', 'ld a,(de)', 'ld a,(hl)')
            and _stack_slot(code[test - 2][1]) and code[test - 1][1] == 'ld (hl),a')


def fold_stack_forwards(assembly: str, *, keep_compare_reads=False,
                        keep_indirect_tests=False) -> str:
    """Forward fresh private, nonvolatile stack stores without pruning writes."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    slot = holder = None
    cleaned = False
    for pos, (at, op) in enumerate(code):
        if setup := re.fullmatch(r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)', op):
            offset = int(setup[1])
            slot = offset if offset < 128 else None
        elif slot is None:
            continue
        elif op in ('inc hl', 'ld a,(hl+)'):
            slot = slot + 1 if slot < 127 else None
        elif op == 'dec hl' and slot > 0:
            slot -= 1
        elif (pos and re.fullmatch(r'or a,(?:[abcde]|\(hl\))', code[pos - 1][1])
              and re.fullmatch(r'jp (?:nz|z|nc|c),\s*\d+\$', op)):
            # A guarded fallthrough retains only the SP-relative address.
            # A label, even immediately after JP, still ends the proof.
            holder = None
        elif re.fullmatch(r'ld \(hl\),[abcde]', op):
            holder = op[-1]
            cleaned = False
            continue
        elif cleanup := re.fullmatch(
                r'lda sp,([1-9][0-9]{0,2})\(sp\)|add sp,#?([1-9][0-9]{0,2})', op):
            # HL is absolute. Discarded arguments must end below HL.
            amount = int(cleanup[1] or cleanup[2])
            if amount <= slot:
                slot -= amount
                cleaned = True
                continue
            slot = None
        elif read := re.fullmatch(r'ld ([abcde]),\(hl\)', op):
            # Some SDCC output retains the explicit load for CP even
            # when it forwards other uses of fresh accumulator spills.
            keep = (keep_compare_reads and holder == read[1] == 'a'
                    and pos + 1 < len(code)
                    and re.fullmatch(r'cp (?:a,)?#0x[0-9a-fA-F]{2}', code[pos + 1][1]))
            if holder is not None and not keep:
                dst = read[1]
                lines[at] = '' if dst == holder else f'\tld\t{dst},{holder}\n'
        elif (holder is not None and (holder == 'a' or cleaned)
              and op == 'xor a,a' and pos + 1 < len(code)
              and code[pos + 1][1] == 'or a,(hl)'
              and not (keep_indirect_tests and _indirect_spill(code, pos))):
            # After cleanup, copy the surviving result into A if needed.
            # OR reads no flags and sets Z from the byte, clearing N/H/C.
            lines[at] = '' if holder == 'a' else f'\tld\ta,{holder}\n'
            lines[code[pos + 1][0]] = f'\tor\ta,{holder}\n'
            # Only direct fallthrough reaches this read. OR and JP leave
            # the saved register, HL and the surviving slot unchanged.
            # LD preserves the test flags. Never carry the proof onward.
            if (cleaned and holder != 'a' and pos + 3 < len(code)
                    and re.fullmatch(r'jp (?:nz|z),\s*\d+\$', code[pos + 2][1])
                    and code[pos + 3][1] == 'ld a,(hl)'):
                lines[code[pos + 3][0]] = f'\tld\ta,{holder}\n'
        elif indirect := re.fullmatch(r'ld \((bc|de)\),a', op):
            # SDCC loads a pointer from the frame and writes a literal
            # through it. HL still addresses the high byte. The store may
            # alias any slot, so retain the address alone.
            high, low = indirect[1]
            if (pos < 4 or [step for _, step in code[pos - 4:pos - 1]] !=
                    [f'ld {low},(hl)', 'inc hl', f'ld {high},(hl)']
                    or not re.fullmatch(r'ld a,#0x[0-9a-fA-F]{2}', code[pos - 1][1])):
                slot = None
        elif not re.fullmatch(
                r'ld a,#0x[0-9a-fA-F]{2}'
                r'|sbc a,\(hl\)|rla|rl a|srl a|(?:and|add) a,#0x[0-9a-fA-F]{2}'
                r'|or a,(?:[abcde]|\(hl\))|ld [bcde],a', op):
            slot = None
        # Arithmetic can preserve the address without preserving the byte.
        holder = None
    return ''.join(lines)


def fold_stack_updates(assembly: str, *, keep_indirect_tests=False) -> str:
    """Forward and prune stores only on private, nonvolatile SDCC stack slots."""
    lines = assembly.splitlines(keepends=True)
    slot = None
    store = holder = None
    code = _instructions(lines)
    for pos, (index, op) in enumerate(code):
        if setup := re.fullmatch(r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)', op):
            offset = int(setup[1])
            slot = offset if offset < 128 else None
            store = holder = None
        elif slot is None:
            continue
        elif op == 'dec hl' and slot > 0:
            # Moving toward SP stays inside the proven stack range. No
            # store or register fact transfers to the neighboring byte.
            slot -= 1
            store = holder = None
        elif cleanup := re.fullmatch(r'lda sp,([1-9]\d{0,2})\(sp\)|add sp,#?([1-9]\d{0,2})', op):
            amount = int(cleanup[1] or cleanup[2])
            slot = slot - amount if amount <= slot else None
            # Cleanup changes SP and flags but never accesses memory.
            # Retain only the pending store for a forwarded calculation.
            # A real read below still cancels deletion before overwrite.
            if (slot is None or holder is None or pos + 1 >= len(code)
                    or not re.fullmatch(r'ld [abcde],' + holder, code[pos + 1][1])):
                store = None
            holder = None
        elif write := re.fullmatch(r'ld \(hl\),([abcde])', op):
            # No intervening memory use. LD changes no flags, so even
            # carry-dependent instructions see the original flags.
            if store is not None:
                lines[store] = ''
            store, holder = index, write[1]
        elif read := re.fullmatch(r'ld ([abcde]),\(hl\)', op):
            dst = read[1]
            if holder is not None:
                lines[index] = '' if dst == holder else f'\tld\t{dst},{holder}\n'
            store = holder = None
        elif op == 'xor a,(hl)':
            # Keep the read and the store it may consume. HL is unchanged.
            store = holder = None
        elif (op == 'xor a,a' and holder == 'a' and pos + 1 < len(code)
              and code[pos + 1][1] == 'or a,(hl)'
              and not (keep_indirect_tests and _indirect_spill(code, pos))):
            # OR A returns the same byte and Z, clearing N/H/C identically.
            lines[index] = ''
            lines[code[pos + 1][0]] = '\tor\ta,a\n'
            slot = None
        elif change := re.fullmatch(
                r'ld ([abcde]),(?:[abcde]|#0x[0-9a-fA-F]{2})|(?:srl|rl) ([abcde])', op):
            if holder == (change[1] or change[2]):
                holder = None
        elif op in ('rla', 'sbc a,a') or re.fullmatch(
                r'(?:and|add|xor|or) a,(?:[abcde]|#0x[\da-fA-F]{2})', op):
            # Sign extension before a mask changes A and flags, never HL
            # or memory. Keep both instructions, including the carry use.
            if holder == 'a':
                holder = None
        else:
            slot = None
    return ''.join(lines)


def fold_register_reloads(assembly: str, *, keep_transfer_copies=False,
                          keep_assignment_copies=False) -> str:
    """Reuse byte literals and copies within a single straight-line block."""
    lines = assembly.splitlines(keepends=True)
    values = {}
    code = _instructions(lines)
    for pos, (index, op) in enumerate(code):
        # Unknown inputs get distinct tokens. A load from memory always
        # produces a fresh token, even when its address looks unchanged.
        load = re.fullmatch(r'ld ([abcde]),([abcde]|#0x[\da-fA-F]{2}|#0)', op)
        if load:
            dst, src = load.groups()
            value = int(src[1:], 16) if src.startswith('#') else values.setdefault(src, object())
            # Keep explicit accumulator staging around indirect transfers
            # in the selective mode. This only vetoes proven deletions.
            keep = (keep_transfer_copies and dst == 'a' and src in 'bcde'
                    and ((pos >= 2 and code[pos - 1][1] == f'ld {src},a'
                          and code[pos - 2][1] in ('ld a,(bc)', 'ld a,(de)', 'ld a,(hl)'))
                         or (pos + 1 < len(code)
                             and code[pos + 1][1] in ('ld (bc),a', 'ld (de),a', 'ld (hl),a'))))
            # SDCC may stage a byte for an indirect store and then copy
            # the same source into the byte result register E. Preserve
            # just that staging copy without retaining earlier rereads.
            if (keep_assignment_copies and dst == 'a' and src in ('b', 'c', 'd')
                    and pos + 2 < len(code)
                    and code[pos + 1][1] in ('ld (bc),a', 'ld (de),a', 'ld (hl),a')
                    and code[pos + 2][1] == f'ld e,{src}'):
                keep = True
            if values.get(dst) == value and not keep:
                lines[index] = ''
            values[dst] = value
        elif change := re.fullmatch(r'ld ([abcde]),\(hl\+?\)|srl ([abcde])', op):
            # SRL changes its operand and flags, leaving other copies intact.
            values.pop(change[1] or change[2], None)
        elif op == 'xor a,a':
            # Keep XOR itself for its flags.
            values['a'] = 0
        elif not re.fullmatch(
                r'push (?:af|bc|de|hl)|inc sp|(?:inc|dec) hl|lda hl,\d+\(sp\)'
                r'|ld hl,#(?:_\w+(?: \+ 0)?|0x[\da-fA-F]{4})'
                r'|ld \(hl\+?\),(?:[abcde]|#0x[\da-fA-F]{2})|ld \(de\),a'
                r'|ldh \(_\w+\+0\),a', op):
            values.clear()
    return ''.join(lines)


def fold_dead_saves(assembly: str) -> str:
    """Drop dead B/C saves and immediately overwritten accumulator results."""
    lines = assembly.splitlines(keepends=True)
    dead = set()
    code = _instructions(lines)
    for pos in reversed(range(len(code))):
        index, op = code[pos]
        # Immediate LDH reads neither A nor F and preserves the flags
        # from before the literal load (including carry for a later SBC).
        if (re.fullmatch(r'ld a,#0x[0-9a-fA-F]{2}', op) and pos + 1 < len(code)
                and re.fullmatch(r'ldh a,\(_\w+\+0\)', code[pos + 1][1])):
            lines[index] = ''
        # Sign extension changes only AF. LD replaces A, then XOR
        # replaces every flag without consuming carry. Keep both kills.
        if (op == 'rla' and pos + 3 < len(code) and code[pos + 1][1] == 'sbc a,a'
                and re.fullmatch(r'ld a,#0x[0-9a-fA-F]{2}', code[pos + 2][1])
                and re.fullmatch(r'xor a,[bcdehl]', code[pos + 3][1])):
            lines[index] = lines[code[pos + 1][0]] = ''
        # A just supplied this byte. If its copy dies after the store,
        # source the same write from A and let the next iteration drop LD.
        if store := re.fullmatch(r'ld \(hl\),([bc])', op):
            reg = store[1]
            if reg in dead and pos and code[pos - 1][1] == f'ld {reg},a':
                lines[index] = '\tld\t(hl),a\n'
            else:
                dead.discard(reg)
            continue
        # Reads of a single BC byte invalidate only that byte's proof.
        # A shift consumes its old operand even if its result is dead.
        if use := re.fullmatch(r'(?:srl |ld [adehl],|xor a,)([bc])', op):
            dead.discard(use[1])
            continue
        if write := re.fullmatch(r'ld ([bc]),([ade]|\(hl\+?\)|#0x[\da-fA-F]{2})', op):
            # Keep memory reads even when their result is dead. Register
            # copies and literal loads have no other effect (including F).
            if not write[2].startswith('(') and write[1] in dead:
                lines[index] = ''
            dead.add(write[1])
        elif op == 'pop bc' or re.fullmatch(r'ld bc,#0x[\da-fA-F]{4}', op):
            dead = {'b', 'c'}
        elif not re.fullmatch(
                r'(?:inc|dec) (?:a|hl)|(?:push|pop) (?:de|hl)|lda hl,\d+\(sp\)'
                r'|lda sp,[1-9]\d{0,2}\(sp\)|add sp,#?[1-9]\d{0,2}'
                r'|ld (?:hl|de),#(?:_\w+(?: \+ 0)?|0x[\da-fA-F]{4})|add hl,de'
                # CPL changes A and flags only. Keep it and propagate BC liveness.
                r'|ld [de],\(hl\+?\)|inc \(hl\)|rl a|cpl|push af|inc sp'
                r'|ld [ade],#0x[\da-fA-F]{2}'
                # DE and immediate LDH addressing never consult B or C.
                r'|ld a,\(de\)|ldh (?:a,\(_\w+\+0\)|\(_\w+\+0\),a)'
                # Pointer construction and spills neither read nor write BC.
                r'|ld [lh],(?:\(hl\)|#0x[\da-fA-F]{2})|ld [ade],[lh]'
                r'|ld \(hl\),[de]|ld (?:\(hl\+?\)|\(de\)),a|ld a,\(hl\+?\)'
                r'|(?:add|sub|and|or|xor) a,(?:a|[de]|\(hl\)|#0x[\da-fA-F]{2})', op):
            dead.clear()
    return ''.join(lines)


def fold_transfer_reloads(assembly: str) -> str:
    """Remove redundant copies around straight-line byte transfers."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    for pos, (index, op) in enumerate(code):
        # Byte setup and the store change neither DE nor flags. Reject
        # location-relative expressions even when both operands look alike.
        if (pos >= 3 and re.fullmatch(r'ld de,#(?:_\w+(?: \+ 0)?|0x[0-9a-fA-F]{4})', op)
                and code[pos - 3][1] == op and code[pos - 1][1] == 'ld (de),a'
                and re.fullmatch(r'ld a,(?:[bcdehl]|#0x[0-9a-fA-F]{2})', code[pos - 2][1])):
            lines[index] = ''

        # Both copies name the same pair in reverse. Keep every intervening
        # memory access, including possible I/O. Argument cleanup also
        # changes SP and flags, neither of which the reverse LD touches.
        copy = re.fullmatch(r'ld ([bcde]),([bcdehl])', op)
        if copy:
            for at, step in code[pos + 1:pos + 8]:
                if step == f'ld {copy[2]},{copy[1]}':
                    lines[at] = ''
                    break
                if copy[2] in 'hl':
                    # SDCC copies a word one byte at a time. For an H/L
                    # source allow only copies that preserve both bytes of
                    # this equality. HL setup below would invalidate it.
                    other = re.fullmatch(r'ld ([bcdehl]),[bcdehl]', step)
                    if other and other[1] not in copy.groups():
                        continue
                    break
                if not re.fullmatch(
                        r'lda hl,\d+\(sp\)|ld hl,#_\w+(?: \+ 0)?|ld a,\(hl\)'
                        r'|ldh \(_\w+\+0\),a|ld \(hl\),a'
                        r'|lda sp,[1-9]\d{0,2}\(sp\)|add sp,#?[1-9]\d{0,2}', step):
                    break

        # HL still points to a live stack byte after discarding arguments.
        # Neither order of the split BC setup can change E, HL or memory.
        if pos < 5 or op != 'ld a,(hl)':
            continue
        setup, store, cleanup, first, second = (item[1] for item in code[pos - 5:pos])
        slot = re.fullmatch(r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)', setup)
        pop = re.fullmatch(r'lda sp,([1-9][0-9]{0,2})\(sp\)|add sp,#?([1-9][0-9]{0,2})', cleanup)
        if (slot and pop and int(pop[1] or pop[2]) <= int(slot[1]) < 128
                and store == 'ld (hl),e'
                and all(re.fullmatch(r'ld [bc],#(?:0x[0-9a-fA-F]{2}|[<>]_\w+)', load)
                        for load in (first, second)) and first[3] != second[3]):
            lines[index] = '\tld\ta,e\n'
    return ''.join(lines)


def _local_definitions(code):
    # An external mapping cannot prove the address of a local definition.
    return {name for _, op in code for name in
               re.findall(r'(?<!\w)(_\w+)\s*(?::|=|\.equ\b)', op, re.I)}


def fold_dead_wram_stores(assembly: str, symbols: dict[str, int]) -> str:
    """Elide intermediate writes only for nonvolatile, interrupt-private fixed WRAM."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    defined = _local_definitions(code)
    occurrences = Counter(int(n) for _, op in code for n in re.findall(r'(\d+)\$', op))
    for pos, (_, op) in enumerate(code):
        setup = re.fullmatch(r'ld hl,#(_[a-zA-Z]\w*)(?: \+ 0)?', op)
        if not setup or setup[1] in defined:
            continue
        name = setup[1]
        addresses = {symbols[key] for key in (name, name[1:]) if key in symbols}
        if len(addresses) != 1 or not 0xc000 <= addresses.pop() < 0xd000:
            continue

        # A guard precedes the entire update. Only its fallthrough can
        # reach the store, even with an unreferenced SDCC local marker.
        # CP preserves the loaded A. OR (HL) requires a fresh load.
        start = pos + 1
        guard = start
        if guard < len(code) and code[guard][1] == 'ld a,(hl)':
            guard += 1
        if (guard + 1 < len(code)
                and re.fullmatch(r'or a,\(hl\)|cp (?:a,)?#0x[0-9a-fA-F]{2}', code[guard][1])
                and re.fullmatch(r'jp (?:nz|z|nc|c),\s*\d+\$', code[guard + 1][1])):
            start = guard + 2
            if start < len(code) and (label := re.fullmatch(r'(\d+)\$:', code[start][1])):
                if occurrences[int(label[1])] != 1:
                    continue
                start += 1

        # Both forms leave the unmasked sum in A. Preserve the register
        # copy even if it outlives the final write. HL never changes.
        window = code[start:start + 6]
        if guard == pos + 2 and start > guard and code[guard][1].startswith('cp '):
            # Count the pre-CP read as the first instruction of the update.
            window = [code[pos + 1]] + window
        body = [instr for _, instr in window]
        if len(body) < 5:
            continue
        if body[0] == 'ld a,(hl)' and re.fullmatch(r'add a,#0x[0-9a-fA-F]{2}', body[1]):
            src = 'a'
        elif body[0] == 'add a,(hl)' and re.fullmatch(r'ld [bcde],a', body[1]):
            src = body[1][3]
        else:
            continue
        if body[2] != f'ld (hl),{src}':
            continue
        # The reload may already have been removed by fold_wram_reloads.
        mask = 4 if body[3] == 'ld a,(hl)' else 3
        if (len(body) > mask + 1 and re.fullmatch(r'and a,#0x[0-9a-fA-F]{2}', body[mask])
                and body[mask + 1] == 'ld (hl),a'):
            for i in range(2, mask):
                lines[window[i][0]] = ''
    return ''.join(lines)


def _external_address(name, symbols, defined):
    if name in defined:
        return -1
    return symbols.get(name, symbols.get(name.lstrip('_'), -1))


def _stack_offset(op):
    slot = re.fullmatch(r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)', op)
    return int(slot[1]) if slot else None


def _stack_slot(op, width=1):
    offset = _stack_offset(op)
    return offset is not None and offset + width <= 128


def fold_adjacent_stack_decrements(assembly: str) -> str:
    """Post-increment a stack store before reading and decrementing its neighbor."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    for pos, (_, setup) in enumerate(code):
        offset = _stack_offset(setup)
        if offset is None or offset >= 127 or pos + 10 > len(code):
            continue
        store, address, hi, lo, read, copy, dec, reset, reload = code[pos + 1:pos + 10]
        if (store[1] != 'ld (hl),a' or address[1] != f'lda hl,{offset + 1}(sp)'
                or not _stack_slot(reset[1]) or reload[1] != 'ld a,(hl)'):
            continue
        ptr = re.fullmatch(r'ld a,\((bc|de)\)', read[1])
        dst = re.fullmatch(r'ld ([bcde]),a', copy[1])
        if not ptr or not dst or dst[1] in ptr[1]:
            continue
        high, low = ptr[1]
        if (hi[1], lo[1], dec[1]) != (f'ld {high},h', f'ld {low},l', f'dec {dst[1]}'):
            continue
        # HL+ reaches the same address. Keep the pointer copy unless BOTH
        # halves are overwritten before any possible use, even on a branch.
        lines[store[0]] = '\tld\t(hl+),a\n'
        lines[address[0]] = ''
        if pos + 10 < len(code) and re.fullmatch(
                rf'ld {ptr[1]},#0x[0-9a-fA-F]{{4}}', code[pos + 10][1]):
            lines[hi[0]] = lines[lo[0]] = ''
        # ADD -1 gives the same byte as DEC. The following LDA sets all
        # flags and LD replaces A before either difference can escape.
        lines[read[0]] = '\tld\ta,(hl)\n'
        lines[copy[0]] = '\tadd\ta,#0xFF\n'
        lines[dec[0]] = f'\tld\t{dst[1]},a\n'
    return ''.join(lines)


def _stack_call_types(source):
    """Recognize a single native, nonbanked C definition and byte prototypes."""
    # Work from sdcpp output, never raw source or inferred call-site names.
    # Exclude inline assembly, pragmas, strings and ambiguous declarations.
    source = re.sub(r'^#line \d+ "unit\.c"$', '', source, flags=re.M)
    if re.search(r"""[#'"/\\]|\b_*asm_*\b""", source):
        return None
    head, brace, body = source.partition('{')
    if not brace or re.search(r'\b(?:extern|nonbanked|banked)\b', body):
        return None
    *declarations, definition = head.split(';')
    byte = r'unsigned char [a-zA-Z_]\w*'
    signature = rf'(void|unsigned char) ([a-zA-Z_]\w*)\((void|{byte}(?:, {byte})*)\) nonbanked'
    caller = re.fullmatch(signature, ' '.join(definition.split()))
    if not caller:
        return None
    callees = {}
    for declaration in declarations:
        if '(' not in declaration:
            continue
        proto = re.fullmatch('extern ' + signature, ' '.join(declaration.split()))
        if not proto or proto[2] in callees or proto[2] == caller[2] or proto[3] == 'void':
            return None
        callees[proto[2]] = (proto[1], proto[3].count(',') + 1)
    return caller[1], caller[2], callees


def _byte_push_start(ops, call, count):
    """Walk back over exactly the declared byte arguments and their loads."""
    pos = call
    for arg in range(count):
        if arg:
            while pos and re.fullmatch(
                    r'lda hl,\d+\(sp\)|inc hl|ld a,(?:\(hl\)|#0x[\da-fA-F]{2})', ops[pos - 1]):
                pos -= 1
        if pos < 2 or ops[pos - 2:pos] != ['push af', 'inc sp']:
            return None
        pos -= 2
    return pos


def _unused_de_copies(ops, calls):
    # DE is caller-scratch in gbz80, but also carries return values. In a
    # void function prove *no* other DE access anywhere, including backedges.
    # Only closed local branches and checked void stack calls are admissible.
    labels = [op for op in ops if re.fullmatch(r'[0-9]+\$:', op)]
    if len({int(label[:-2]) for label in labels}) != len(labels):
        return []
    copies = []
    for i, op in enumerate(ops):
        if op == 'ld d,h' and ops[i + 1:i + 2] == ['ld e,l']:
            copies.extend((i, i + 1))
        elif op == 'ld e,l' and i and ops[i - 1] == 'ld d,h':
            continue
        elif branch := re.fullmatch(r'j[pr] (?:(?:nz|z|nc|c),)?([0-9]+\$)', op):
            if branch[1] + ':' not in labels:
                return []
        elif i in calls or op in labels:
            continue
        elif not re.fullmatch(
                r'push (?:bc|af)|pop bc|inc sp|lda (?:sp|hl),-?\d+\(sp\)'
                r'|(?:inc|dec) (?:hl|\(hl\))|ld hl,#_\w+ \+ 0|ldh \(_\w+\+0\),a'
                r'|ld (?:[abc]|\(hl\+?\)),(?:[abc]|\(hl\+?\)|#(?:[<>]_\w+|0x[\da-fA-F]{2}))'
                r'|(?:add|adc|sbc|or|xor) a,(?:[abc]|\(hl\)|#0x[\da-fA-F]{2})'
                r'|cp (?:[abc]|\(hl\))|rla', op):
            return []
    return copies


def fold_stack_call_saves(assembly: str, source: str) -> str:
    """Drop unused register copies under SDCC 2.2.1's stack-only C ABI."""
    types = _stack_call_types(source)
    if not types:
        return assembly
    result, name, callees = types
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    ops = [op for _, op in code]
    start, end = f'___{name}_start:', f'___{name}_end:'
    if [op for op in ops if ':' in op and not re.fullmatch(r'[0-9]+\$:', op)] != [
            start, f'_{name}:', end]:
        return assembly
    first, stop = ops.index(start) + 1, ops.index(end)
    if ops[first] != f'_{name}:' or stop <= first + 1 or ops[stop - 1] != 'ret':
        return assembly

    # The pinned gbz80 port disables register parameters. Require a direct
    # compiler call, one PUSH AF / INC SP per declared byte, and matching
    # cleanup. A push or an external symbol alone says nothing about the ABI.
    externs = {op[7:] for op in ops[:first] if op.startswith('.globl _')} - _local_definitions(code)
    code = code[first + 1:stop - 1]
    ops = [op for _, op in code]
    calls = set()
    for i, (line, op) in enumerate(code):
        call = re.fullmatch(r'call _(\w+)', op)
        if not call or call[1] not in callees or '_' + call[1] not in externs:
            continue
        kind, count = callees[call[1]]
        if lines[line - 1].strip() != '; genCall' or count > 127:
            continue
        cleanup = i + 1 + (kind != 'void')
        if cleanup >= len(ops) or ops[cleanup] != f'lda sp,{count}(sp)':
            continue
        start_push = _byte_push_start(ops, i, count)
        if start_push is None:
            continue
        if kind == 'void':
            calls.add(i)
        # All arguments use A. The first instruction after CALL
        # overwrites the saved byte with the byte result from E.
        elif start_push and (save := re.fullmatch(r'ld ([bc]),a', ops[start_push - 1])):
            if ops[i + 1] == f'ld {save[1]},e':
                lines[code[start_push - 1][0]] = ''

    if result == 'void':
        for i in _unused_de_copies(ops, calls):
            lines[code[i][0]] = ''
    return ''.join(lines)


def fold_stack_register_tests(assembly: str) -> str:
    """Test a freshly stored register on a private, nonvolatile stack slot."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    stack = False
    for pos, (_, op) in enumerate(code):
        if _stack_slot(op):
            stack = True
        elif not stack:
            continue
        elif store := re.fullmatch(r'ld \(hl\),([bcde])', op):
            if [step for _, step in code[pos + 1:pos + 3]] == ['xor a,a', 'or a,(hl)']:
                # R | R == 0 | R, including Z and cleared N/H/C.
                lines[code[pos + 1][0]] = f'\tld\ta,{store[1]}\n'
                lines[code[pos + 2][0]] = f'\tor\ta,{store[1]}\n'
            stack = False
        else:
            # Track only the address up to the store, never a prior value.
            # Even aliasing writes through BC/DE precede the fresh spill.
            stack = bool(re.fullmatch(
                r'ld a,(?:\(hl\)|#[<>]_\w+|#0x[0-9a-fA-F]{2})|ld [bcde],a'
                r'|(?:add|adc) a,(?:[abcde]|#0x[0-9a-fA-F]{2})'
                r'|ld \((?:bc|de)\),a|inc (?:bc|de)', op))
    return ''.join(lines)


def _saved_hram_index(ops, end, reg):
    """Prove a previous copy of this index survives a zero-test fallthrough."""
    if end < 7 or not re.fullmatch(r'jp (?:nz|z),\s*\d+\$', ops[end - 1]):
        return False
    # The only intervening write is to a private stack slot. Never
    # interpret an arbitrary indirect store as disjoint from HRAM.
    if (not _stack_slot(ops[end - 5])
            or ops[end - 4:end - 1] != ['ld (hl),a', 'xor a,a', 'or a,(hl)']):
        return False
    i = end - 6
    # Address arithmetic and the indexed read affect only AF and DE.
    while i >= 1 and re.fullmatch(
            r'ld a,#[<>]_\w+|add a,[bc]|ld [de],a|adc a,#0x00|ld a,\(de\)', ops[i]):
        i -= 1
    return i >= 1 and ops[i] == f'ld {reg},a' and ops[i - 1] == ops[end]


def fold_indexed_hram_reloads(assembly: str, symbols: dict[str, int]) -> str:
    """Require private stack spills disjoint from nonvolatile, interrupt-private HRAM."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    defined = _local_definitions(code)
    ops = [op for _, op in code]
    for i in range(len(ops) - 13):
        read = re.fullmatch(r'ldh a,\((_[a-zA-Z]\w*)\+0\)', ops[i])
        if not read or not 0xff80 <= _external_address(read[1], symbols, defined) <= 0xfffe:
            continue
        if read[1] in symbols and symbols.get(read[1][1:], symbols[read[1]]) != symbols[read[1]]:
            continue
        save = re.fullmatch(r'ld ([bc]),a', ops[i + 1])
        if (not save or not re.fullmatch(r'ld de,#_\w+(?: \+ 0)?', ops[i + 2])
                or ops[i + 3:i + 8] != [f'ld l,{save[1]}', 'ld h,#0x00', 'add hl,de',
                                         'ld a,l', 'ld d,h']
                or not _stack_slot(ops[i + 8], width=2)
                or ops[i + 9:i + 12] != ['ld (hl+),a', 'ld (hl),d', ops[i]]):
            continue
        # Neither B nor C changes in the address calculation. The immediate
        # kills A before use, and LDH and both forms of LD preserve flags.
        dest = re.fullmatch(r'ld ([bc]),a', ops[i + 12])
        if dest and re.fullmatch(r'ld a,#<_\w+', ops[i + 13]):
            lines[code[i + 11][0]] = ''
            already_saved = dest[1] == save[1] or _saved_hram_index(ops, i, dest[1])
            lines[code[i + 12][0]] = ('' if already_saved else
                                       f'\tld\t{dest[1]},{save[1]}\n')
    return ''.join(lines)


def fold_indexed_stack_reloads(assembly: str, symbols: dict[str, int]) -> str:
    """Reuse a private nonvolatile stack byte after storing it to indexed WRAM."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    defined = _local_definitions(code)
    ops = [op for _, op in code]
    for i in range(len(ops) - 10):
        read = i + 8
        if base := re.fullmatch(r'ld de,#(_[a-zA-Z]\w*)(?: \+ 0)?', ops[i]):
            if not (_stack_slot(ops[i + 1])
                    and ops[i + 2:i + 7] == ['ld l,(hl)', 'ld h,#0x00', 'add hl,de',
                                              'ld e,l', 'ld d,h']
                    and _stack_slot(ops[i + 7])):
                continue
        elif base := re.fullmatch(r'ld a,#<(_[a-zA-Z]\w*)', ops[i + 2]):
            # ADD's carry feeds ADC. HL still addresses the index slot,
            # so each DEC must stay within the nonnegative stack offsets.
            offset = _stack_offset(ops[i])
            index = re.fullmatch(r'ld ([bc]),\(hl\)', ops[i + 1])
            if (offset is None or offset > 127 or not index
                    or ops[i + 3:i + 8] != [f'add a,{index[1]}', 'ld e,a', f'ld a,#>{base[1]}',
                                           'adc a,#0x00', 'ld d,a']):
                continue
            while read < len(ops) and ops[read] == 'dec hl' and offset:
                read += 1
                offset -= 1
        else:
            continue
        # Zero-extension bounds DE to base..base+255. Exclude bank
        # switches, DMA and I/O even at the largest possible index.
        if (0xc000 <= _external_address(base[1], symbols, defined) <= 0xcf00
                and ops[read:read + 3] == ['ld a,(hl)', 'ld (de),a', 'ld a,(hl)']):
            # Even an alias writes the same byte. A, HL and flags survive.
            lines[code[read + 2][0]] = ''
    return ''.join(lines)


def fold_guarded_hram_reloads(assembly: str, symbols: dict[str, int]) -> str:
    """Caller asserts HRAM variables are nonvolatile and interrupt-private."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    defined = _local_definitions(code)
    # CP and conditional JP leave A intact. Only the untaken edge can
    # reach this exact repeat, and LDH itself leaves flags unchanged.
    for read, test, jump, reload in zip(code, code[1:], code[2:], code[3:]):
        load = re.fullmatch(r'ldh a,\((_\w+)\+0\)', read[1])
        if (load and reload[1] == read[1]
                and re.fullmatch(r'cp (?:a,)?#0x[0-9a-fA-F]{2}', test[1])
                and re.fullmatch(r'jp (?:nz|z|nc|c),\s*\d+\$', jump[1])
                and 0xff80 <= _external_address(load[1], symbols, defined) <= 0xfffe):
            lines[reload[0]] = ''
    return ''.join(lines)


def fold_wram_reloads(assembly: str, symbols: dict[str, int]) -> str:
    """Caller asserts fixed WRAM in this unit is nonvolatile and interrupt-private."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    defined = _local_definitions(code)
    # Only compiler-private one-byte spills in a wholly fixed WRAM
    # data area qualify. OR with the stored register preserves all flags.
    data = symbols.get('area:_DATA', -1)
    if 0xc000 <= data < 0xd000:
        spills = set()
        in_data = False
        for j, (_, op) in enumerate(code):
            if op.startswith('.area '):
                in_data = op == '.area _DATA'
            elif in_data and re.fullmatch(r'_\w+_sloc\d+_\d+_\d+:', op):
                spills.add(op[:-1])
            elif in_data and op == '.ds 1':
                data += 1
            elif in_data:
                spills.clear()
                break
        if data <= 0xd000:
            for j in range(len(code) - 3):
                setup, store, clear, test = code[j:j + 4]
                dest = re.fullmatch(r'ld hl,#(_\w+) \+ 0', setup[1])
                reg = re.fullmatch(r'ld \(hl\),([bcde])', store[1])
                if (dest and dest[1] in spills and reg and clear[1] == 'xor a,a'
                        and test[1] == 'or a,(hl)'):
                    lines[clear[0]] = f'\tld\ta,{reg[1]}\n'
                    lines[test[0]] = f'\tor\ta,{reg[1]}\n'
    # Count all uses, including data references and leading-zero aliases.
    occurrences = Counter(int(n) for _, op in code for n in re.findall(r'(\d+)\$', op))
    for pos, (_, op) in enumerate(code):
        setup = re.fullmatch(r'ld hl,#(_\w+)(?: \+ 0)?', op)
        if not setup or setup[1] in defined or not lines[code[pos][0]]:
            continue
        name = setup[1]
        address = symbols.get(name, symbols.get(name.lstrip('_'), -1))
        if not 0xc000 <= address < 0xd000:
            continue

        # HL stays fixed. A byte update may change A and flags, but the
        # store establishes A == (HL) again. Never remove the store.
        i = pos + 1
        if i == len(code):
            continue
        # A store to resolved HRAM cannot alias fixed WRAM or switch
        # banks. Preserve the write and copy the unchanged byte from A.
        if code[i][1] == 'ld a,(hl)' and i + 2 < len(code):
            store = re.fullmatch(r'ldh \((_\w+)\+0\),a', code[i + 1][1])
            dest = re.fullmatch(r'ld ([bcde]),\(hl\)', code[i + 2][1])
            if (store and dest
                    and 0xff80 <= _external_address(store[1], symbols, defined) <= 0xfffe):
                lines[code[i + 2][0]] = f'\tld\t{dest[1]},a\n'
                continue

        # SDCC computes DE = base + unsigned C. Require the entire
        # 256-byte range to be fixed WRAM and exclude the source byte.
        # C and HL survive, and replacing the last LD preserves flags.
        if code[i][1] == 'ld c,(hl)' and i + 9 < len(code):
            base = re.fullmatch(r'ld a,#<(_\w+)', code[i + 1][1])
            if base:
                start = _external_address(base[1], symbols, defined)
                if (0xc000 <= start <= 0xcf00 and not start <= address <= start + 255
                        and [op for _, op in code[i + 2:i + 7]] == [
                            'add a,c', 'ld e,a', f'ld a,#>{base[1]}', 'adc a,#0x00', 'ld d,a']
                        and re.fullmatch(r'ld a,#0x[0-9a-fA-F]{2}', code[i + 7][1])
                        and code[i + 8][1] == 'ld (de),a' and code[i + 9][1] == 'ld a,(hl)'):
                    lines[code[i + 9][0]] = '\tld\ta,c\n'
                    continue

        # An ALU result may be saved for later use as well as written
        # back. Keep both effects. Only the immediate reread is redundant.
        if i + 3 < len(code) and code[i][1] == 'add a,(hl)':
            copy = re.fullmatch(r'ld ([bcde]),a', code[i + 1][1])
            if (copy and code[i + 2][1] == f'ld (hl),{copy[1]}'
                    and code[i + 3][1] == 'ld a,(hl)'):
                lines[code[i + 3][0]] = ''
            continue
        # Argument cleanup changes SP and flags only. Keep it and the
        # write, and source the next byte from the unchanged register.
        saved = re.fullmatch(r'ld \(hl\),([bcde])', code[i][1])
        if saved and i + 2 < len(code) and re.fullmatch(
                r'lda sp,[1-9]\d{0,2}\(sp\)|add sp,#?[1-9]\d{0,2}', code[i + 1][1]):
            if code[i + 2][1] == 'ld a,(hl)':
                lines[code[i + 2][0]] = f'\tld\ta,{saved[1]}\n'
            continue
        # A subtraction guard consumes (HL) but preserves HL. Only the
        # subsequent fallthrough load starts the ordinary update proof.
        if code[i][1] in ('sub a,(hl)', 'sbc a,(hl)'):
            i += 1
            if i < len(code) and re.fullmatch(r'ld [bcde],a', code[i][1]):
                i += 1
            if i < len(code) and re.fullmatch(r'cp (?:a,)?#0x[\da-fA-F]{2}', code[i][1]):
                i += 1
            if (i + 1 >= len(code) or not re.fullmatch(r'jp (?:nz|z|nc|c),\s*\d+\$', code[i][1])
                    or code[i + 1][1] != 'ld a,(hl)'):
                continue
            i += 1
        loaded = code[i][1] == 'ld a,(hl)'
        if loaded:
            i += 1
            # BIT preserves A and HL. Only the immediate untaken edge
            # reaches this reload, which also leaves the BIT flags intact.
            if (i + 2 < len(code) and re.fullmatch(r'bit [0-7],\s*a', code[i][1])
                    and re.fullmatch(r'jp (?:nz|z),\s*\d+\$', code[i + 1][1])
                    and code[i + 2][1] == 'ld a,(hl)'):
                lines[code[i + 2][0]] = ''
                continue
            if i < len(code) and re.fullmatch(
                    r'(?:add|sub|and|or|xor) a,(?:#0x[\da-fA-F]{2}|[bcde])|(?:inc|dec) a',
                    code[i][1]):
                i += 1
                loaded = False
        if i < len(code) and code[i][1] == 'ld (hl),a':
            i += 1
            if i < len(code) and code[i][1] == 'ld a,(hl)':
                lines[code[i][0]] = ''
                i += 1
        elif not loaded:
            continue

        # CP and self-OR preserve A. Only fallthrough reaches the reload,
        # and deleting LD preserves the test flags on both successors.
        while (i + 2 < len(code)
               and re.fullmatch(r'cp (?:a,)?#0x[\da-fA-F]{2}|or (?:a,)?a', code[i][1])
               and re.fullmatch(r'jp (?:nz|z|nc|c),\s*\d+\$', code[i + 1][1])):
            i += 2
            # On direct fallthrough A still equals the fixed byte. A
            # register copy preserves the comparison flags and HL.
            if dest := re.fullmatch(r'ld ([bcde]),\(hl\)', code[i][1]):
                lines[code[i][0]] = f'\tld\t{dest[1]},a\n'
                break
            label = re.fullmatch(r'(\d+)\$:', code[i][1])
            if label and occurrences[int(label[1])] == 1:
                i += 1
            # SDCC may repeat the fixed HL setup as well as the read.
            if i + 1 < len(code) and code[i][1] == op and code[i + 1][1] == 'ld a,(hl)':
                lines[code[i][0]] = ''
                i += 1
            if i == len(code) or code[i][1] != 'ld a,(hl)':
                break
            lines[code[i][0]] = ''
            i += 1
    return ''.join(lines)


def fold_stack_hram_reloads(assembly: str, symbols: dict[str, int]) -> str:
    """Keep a private stack byte in A across one ordinary HRAM store."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    defined = {match[1] for _, op in code
               if (match := re.match(r'(_\w+)\s*[:=]', op))}
    for setup, read, write, reload in zip(code, code[1:], code[2:], code[3:]):
        slot = re.fullmatch(r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)', setup[1])
        store = re.fullmatch(r'ldh \((_\w+)\+0\),a', write[1])
        if (not slot or int(slot[1]) > 127 or not store
                or read[1] != 'ld a,(hl)' or reload[1] != read[1]):
            continue
        # Match the linker's symbol lookup. I/O can switch banks or start
        # DMA. HRAM cannot, and even an alias would write the same byte.
        name = store[1]
        address = symbols.get(name, symbols.get(name.lstrip('_'), -1))
        if name not in defined and 0xff80 <= address <= 0xfffe:
            lines[reload[0]] = ''
    return ''.join(lines)


def fold_dead_byte_reloads(assembly: str) -> str:
    """Elide temporary loads only with a definite overwrite before use."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    # Work backwards. Only a definite overwrite starts a proof. A local
    # forward JP requires the proof at its target AND on any fallthrough.
    # Reject ambiguous numeric labels, including leading-zero aliases.
    labels = {}
    for pos, (_, op) in enumerate(code):
        if label := re.match(r'([0-9]+)\$:', op):
            number = int(label[1])
            labels[number] = None if number in labels else pos

    mask = re.compile(r'and a,#0x[0-9a-fA-F]{2}')
    dead = [set() for _ in range(len(code) + 1)]
    targets = {}
    for pos in reversed(range(len(code))):
        index, op = code[pos]
        after = dead[pos + 1]
        if label := re.fullmatch(r'([0-9]+)\$:', op):
            if labels[int(label[1])] == pos:
                targets[label[1]] = after
            dead[pos] = after
        elif branch := re.fullmatch(r'jp (?:(nz|z|nc|c),\s*)?([0-9]+)\$', op):
            taken = targets.get(branch[2], set())
            dead[pos] = taken & after if branch[1] else taken
        elif branch := re.fullmatch(r'jr (?:nz|z|nc|c),\s*([0-9]+)\$', op):
            # SDCC branches over a JP. Require both forward destinations
            # to prove the kill, including the short branch's exact label.
            if (pos + 2 < len(code) and re.fullmatch(r'jp [0-9]+\$', code[pos + 1][1])
                    and code[pos + 2][1] == branch[1] + '$:'):
                dead[pos] = targets.get(branch[1], set()) & after
        elif op == 'pop bc' or re.fullmatch(r'ld bc,#0x[\da-fA-F]{4}', op):
            dead[pos] = {'b', 'c'}
        elif kill := re.fullmatch(r'ld ([bc]),(?:a|\(hl\)|#0x[\da-fA-F]{2})', op):
            dead[pos] = after | {kill[1]}
        elif mask.fullmatch(op) or re.fullmatch(
                r'cp (?:a,)?#0x[\da-fA-F]{2}|bit [0-7],a|or a,a'
                r'|ld hl,#_\w+(?: \+ 0)?|ld \(hl\),(?:a|#0x[\da-fA-F]{2})', op):
            dead[pos] = after
        elif ':' in op or op.startswith('.'):
            targets.clear()

        # Neither LD affects flags. Preserve the single memory read or
        # take the other byte of BC directly, before the mask changes A.
        load = re.fullmatch(r'ld ([bc]),(\(hl\)|[bc])', op)
        if (load and load[1] != load[2] and pos + 2 < len(code)
                and (load[2] == '(hl)' or mask.fullmatch(code[pos + 2][1]))
                and code[pos + 1][1] == 'ld a,' + load[1] and load[1] in dead[pos + 2]):
            lines[index] = f'\tld\ta,{load[2]}\n'
            lines[code[pos + 1][0]] = ''
    # A narrowed stack word can still have a high-byte fetch. INC HL
    # and LD preserve flags. Require a private two-byte spill, an immediate
    # reset of HL, and a straight-line overwrite of the high temporary.
    code = _instructions(lines)
    ops = [op for _, op in code]
    for i, op in enumerate(ops):
        if (i + 9 >= len(ops) or not _stack_slot(op, width=2)
                or ops[i + 1:i + 5] != ['ld (hl+),a', 'ld (hl),#0x00', 'dec hl', 'ld a,(hl)']
                or not mask.fullmatch(ops[i + 5]) or ops[i + 7] != 'inc hl'
                or not _stack_slot(ops[i + 9])):
            continue
        low = re.fullmatch(r'ld ([bcde]),a', ops[i + 6])
        high = re.fullmatch(r'ld ([bcde]),\(hl\)', ops[i + 8])
        if not low or not high or low[1] == high[1]:
            continue
        j = i + 10
        while j < len(ops) and ops[j] in ('inc hl', 'dec hl', 'ld (hl),' + low[1]):
            j += 1
        if j < len(ops) and ops[j] == ops[i + 8]:
            lines[code[i + 7][0]] = lines[code[i + 8][0]] = ''
    return ''.join(lines)


def fold_store_zero_tests(assembly: str, symbols: dict[str, int]) -> str:
    """Reuse A immediately after a store. Pass symbols only for stable private WRAM."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    defined = _local_definitions(code)
    for pos, (at, op) in enumerate(code):
        # A and the saved byte agree. Keep the write in place, even if
        # it targets I/O. OR sets Z from the same byte and clears N/H/C.
        if pos >= 2 and op == 'or a,a':
            saved = re.fullmatch(r'ld ([bcde]),a', code[pos - 2][1])
            if saved and code[pos - 1][1] == f'ld (hl),{saved[1]}':
                lines[at] = f'\tor\ta,{saved[1]}\n'
        if pos < 4 or code[pos - 1][1] != 'xor a,a':
            continue
        store = re.fullmatch(r'ld \((bc|de)\),a', code[pos - 2][1])
        if not store:
            continue
        # The pointer fetch changes both halves of its pair and HL.
        # Only a copy in the other pair survives. Preserve every access.
        high, low = store[1]
        test = re.fullmatch(r'or a,([bcde])', op)
        if test and test[1] not in store[1] and pos >= 7:
            if [step for _, step in code[pos - 7:pos - 2]] == [
                    f'ld {test[1]},a', 'inc hl', f'ld {low},(hl)', 'inc hl', f'ld {high},(hl)']:
                lines[code[pos - 1][0]] = ''
        # A store of the very byte just read cannot change its value,
        # even if the pointer aliases HL. Require ordinary fixed WRAM
        # throughout the transfer. Do not forward any later reload.
        if op == 'or a,(hl)' and code[pos - 3][1] == 'ld a,(hl)':
            setup = re.fullmatch(r'ld hl,#(_\w+)(?: \+ 0)?', code[pos - 4][1])
            if setup and 0xc000 <= _external_address(setup[1], symbols, defined) < 0xd000:
                lines[code[pos - 1][0]] = ''
                lines[at] = '\tor\ta,a\n'
    return ''.join(lines)


def fold_zero_test_reloads(assembly: str, *, keep_indirect_tests=False) -> str:
    """Run after local forwarding with python3 tools/match/a_reloads.py < in.asm > out.asm."""
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    for pos, (at, op) in enumerate(code):
        if pos and op == 'or a,a' and code[pos - 1][1] == 'ld a,e':
            # A == E, so OR E produces identical A and flags.
            lines[at] = '\tor\ta,e\n'
        if (pos >= 2 and op == 'or a,a'
                and re.fullmatch(r'and a,#0x[0-9a-fA-F]{2}', code[pos - 2][1])
                and re.fullmatch(r'ld [bcde],a', code[pos - 1][1])):
            # The saved mask result equals A. Keep OR to clear H.
            lines[at] = f'\tor\ta,{code[pos - 1][1][3]}\n'
        if pos < 3 or op != 'or a,(hl)' or code[pos - 1][1] != 'xor a,a':
            continue
        if code[pos - 2][1] != 'ld (hl),a':
            continue
        if keep_indirect_tests and _indirect_spill(code, pos - 1):
            continue
        setup = pos - 3
        decrement = code[setup][1] == 'dec hl'
        if decrement:
            setup -= 1
            # SDCC materializes carry as a Boolean before spilling it one
            # slot lower. None of these four instructions changes HL.
            if setup >= 4 and code[setup][1] == 'rla':
                read, compare, zero = code[setup - 3:setup]
                if (read[1] == 'ld a,(hl)'
                        and re.fullmatch(r'cp (?:a,)?#0x[0-9a-fA-F]{2}', compare[1])
                        and zero[1] == 'ld a,#0x00'):
                    setup -= 4
        if setup < 0:
            continue
        slot = re.fullmatch(r'lda hl,(0|[1-9][0-9]{0,2})\(sp\)', code[setup][1])
        if slot and int(decrement) <= int(slot[1]) < 128:
            # OR A tests the stored byte and clears N/H/C just like XOR; OR (HL).
            lines[code[pos - 1][0]] = ''
            lines[at] = '\tor\ta,a\n'
    return ''.join(lines)


if __name__ == '__main__':
    import sys

    sys.stdout.write(fold_zero_test_reloads(sys.stdin.read()))
