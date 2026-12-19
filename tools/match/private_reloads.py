"""Native stack-ABI folds for private locals and interrupt-private fixed WRAM."""
import re
from collections import Counter

from a_reloads import _instructions, _local_definitions, _stack_offset, _stack_slot


def fold_private_reloads(assembly, source, symbols):
    if not source or re.search(r'\b_*(asm|volatile|naked|interrupt)_*\b', source):
        return assembly
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    ops = [op for _, op in code]
    defined = _local_definitions(code)
    occurrences = Counter(int(n) for op in ops for n in re.findall(r'(\d+)\$', op))

    def emit(i, *instructions):
        lines[code[i][0]] = ''.join('\t' + s.replace(' ', '\t', 1) + '\n' for s in instructions)

    for i, op in enumerate(ops):
        # An adjacent reload after a private stack sum returns A, flags intact.
        if op == 'ld (hl),a' and ops[i+1:i+2] == ['ld a,(hl)']:
            direct = i >= 2 and _stack_slot(ops[i-2]) and ops[i-1] == 'add a,(hl)'
            guarded = (i >= 6 and _stack_slot(ops[i-6])
                       and ops[i-5:i-3] == ['ld (hl),e', 'ld a,e']
                       and ops[i-3].startswith('cp #')
                       and re.fullmatch(r'jp n?[cz],\d+\$', ops[i-2])
                       and ops[i-1].startswith('add a,#'))
            if direct or guarded:
                emit(i+1)
        # A string of literal comparisons preserves A and HL. A compiler
        # label in the string must have no other references.
        load = re.fullmatch(r'ld hl,#(_\w+) \+ 0', op)
        if (load and load[1] not in defined and 0xc000 <= symbols.get(load[1][1:], -1) < 0xd000
                and ops[i+1:i+2] == ['ld a,(hl)']):
            j = i+2
            while (j+1 < len(ops) and re.fullmatch(r'cp (?:a,)?#0x[\da-fA-F]{2}', ops[j])
                   and re.fullmatch(r'jp n?[cz],\d+\$', ops[j+1])):
                j += 2
                if j < len(ops) and (label := re.fullmatch(r'(\d+)\$:', ops[j])):
                    if occurrences[int(label[1])] != 1:
                        break
                    j += 1
            if j > i+2 and ops[j:j+4] == [op, 'ld c,(hl)', 'ld b,#0x00', 'ld a,c']:
                emit(j)
                emit(j+1, 'ld c,a')
                emit(j+3)
        # BIT preserves A. Both paths overwrite C before use. SP cleanup
        # leaves HL at the byte just stored from the return register.
        if (i+13 < len(ops) and _stack_slot(op) and ops[i+1] == 'ld (hl),e'
                and re.fullmatch(r'lda sp,\d+\(sp\)', ops[i+2])
                and ops[i+3:i+5] == ['ld c,e', 'ld a,c']
                and re.fullmatch(r'bit [0-7],a', ops[i+5])
                and (jump := re.fullmatch(r'jp n?z,(\d+\$)', ops[i+6]))
                and ops[i+7:i+9] == ['ld c,(hl)', 'ld a,c']
                and ops[i+9].startswith('and a,#') and ops[i+10].startswith('ld hl,#')
                and ops[i+11:i+13] == ['ld (hl),a', jump[1]+':']
                and ops[i+13].startswith('ld c,#')):
            emit(i+3)
            emit(i+4, 'ld a,e')
            emit(i+7)
            emit(i+8)
    # Only addresses of declared external arrays may escape the unit.
    arrays = set(re.findall(r'\b(\w+)\s*\[\s*\]', source.partition('{')[0]))
    body = source.partition('{')[2].replace('&&', ' ')
    for name in arrays:
        body = re.sub(r'&' + name + r'\[', '[', body)
    if '&' not in re.sub(r'&(?:=|\s*(?:\(int\)\s*)?\d)', '', body):
        _promote_index(ops, emit, symbols, defined)
    return ''.join(lines)


def _no_frame_access(ops, start, labels):
    """Prove the rest of the control flow uses no local addresses.

    Start with HL holding the last byte argument's address. Require an
    immediate single read, then no further indirect HL use until reset.
    Native stack-ABI calls cannot acquire a pointer to a private slot.
    """
    if ops[start:start+1] != ['ld a,(hl)']:
        return False
    pending = [(start+1, True)]
    seen = set()
    while pending:
        i, local = pending.pop()
        if (i, local) in seen:
            continue
        seen.add((i, local))
        if i >= len(ops):
            return False
        op = ops[i]
        if op == 'ret':
            continue
        if branch := re.fullmatch(r'j[pr] (n?[cz],)?(\d+\$)', op):
            if branch[2] not in labels:
                return False
            pending.append((labels[branch[2]], local))
            if not branch[1]:
                continue
        elif op.startswith('ld hl,#'):
            local = False
        elif not re.fullmatch(r'\d+\$:|push (?:af|bc)|pop bc|inc sp|lda sp,\d+\(sp\)'
                              r'|call _\w+|ld [abcde],(?:[abcde]|#.+)|ld bc,#.+', op):
            if local or not re.fullmatch(r'inc (?:hl|\(hl\))|ld a,\(hl\)|ldh \(_\w+\+0\),a', op):
                return False
        pending.append((i+1, local))
    return True


def _promote_index(ops, emit, symbols, defined):
    """Promote a twice-used byte index from a return spill to C.

    Accept a straight-line interval with no BC access, no calls, and
    private stack writes disjoint from the spill. The second use forms
    a word in BC directly instead of shuffling HL through reversed BC.
    """
    from register_layout import _dead

    labels = {op[:-1]: i for i, op in enumerate(ops) if re.fullmatch(r'\d+\$:', op)}
    if len({int(k[:-1]) for k in labels}) != sum(op.endswith('$:') for op in ops):
        return
    frames = [int(m[1]) for op in ops if (m := re.fullmatch(r'lda sp,-(\d+)\(sp\)', op))]
    if len(frames) != 1 or frames[0] > 127:
        return
    for i, op in enumerate(ops):
        if (not _stack_slot(op) or i+6 >= len(ops) or ops[i+1] != 'ld (hl),e'
                or not (cleanup := re.fullmatch(r'lda sp,(\d+)\(sp\)', ops[i+2]))
                or not ops[i+3].startswith('ld de,#')
                or ops[i+4:i+7] != ['ld l,(hl)', 'ld h,#0x00', 'add hl,de']):
            continue
        slot = _stack_offset(op) - int(cleanup[1])
        if not 0 <= slot < frames[0]:
            continue
        # Track every possible access to the old home. Only direct
        # non-stack reads and stores to other stack bytes may intervene.
        hl = None
        j = i+7
        while j < len(ops):
            step = ops[j]
            if _stack_slot(step):
                hl = _stack_offset(step)
            elif step.startswith('ld hl,#') or step == 'add hl,de':
                hl = None
            elif step in ('inc hl', 'dec hl') and hl is not None:
                hl += 1 if step == 'inc hl' else -1
            elif re.fullmatch(r'ld \(hl\+?\),[ade]|ld [adel],\(hl\)', step):
                if hl == slot or (hl is None and step.startswith('ld (')):
                    break
                if '(hl+)' in step:
                    hl += 1
                if step.startswith('ld l,'):
                    hl = None
            elif hl is not None and re.fullmatch(r'ld [ade],[hl]|ld h,#0x00', step):
                break
            elif not re.fullmatch(r'ld [ade],[ahl]|ld h,#0x00|ld a,\(de\)|add a,#0x[\da-fA-F]{2}', step):
                break
            j += 1
        if j+18 >= len(ops) or hl is None:
            continue
        table = re.fullmatch(r'ld de,#(_\w+) \+ 0', ops[j])
        if (not table or table[1] in defined or table[1][1:] not in symbols
                or _stack_offset(ops[j+1]) != slot
                or ops[j+2:j+9] != ['ld l,(hl)', 'ld h,#0x00', 'add hl,de', 'ld b,l',
                                    'ld c,h', 'ld e,b', 'ld d,c']
                or not _stack_slot(ops[j+9])):
            continue
        offset = _stack_offset(ops[j+9])
        # Neither source may be the old home. Restore DE, HL, A and C,
        # and replace all flags before any consumer. B must be dead.
        if (offset == slot or not 0 <= offset-hl <= 2
                or ops[j+10:j+17] != ['ld l,(hl)', 'ld h,#0x00', 'add hl,de',
                                       'ld e,l', 'ld d,h', 'ld a,(de)', 'ld c,a']
                or not _stack_slot(ops[j+17]) or _stack_offset(ops[j+17]) == slot
                or not _dead(ops, labels, j+17, 'b', False)
                or not _no_frame_access(ops, j+18, labels)):
            continue
        emit(i, 'ld c,e')
        emit(i+1)
        emit(i+4, 'ld l,c')
        emit(j, f'ld a,#<{table[1]}', 'add a,c', 'ld c,a',
             f'ld a,#>{table[1]}', 'adc a,#0x00', 'ld b,a', *(['inc hl'] * (offset-hl)))
        for k in range(j+1, j+10):
            emit(k)
        emit(j+12, 'add hl,bc')
