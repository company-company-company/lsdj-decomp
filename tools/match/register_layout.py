"""Alternative register choices for native gbz80 stack-ABI C."""
import re

from a_reloads import _instructions


def _dead(ops, labels, start, regs, void):
    """Check every successor until overwrite. Unknown operations may read anything."""
    pending = [(start, frozenset(regs))]
    visited = set()
    while pending:
        i, live = pending.pop()
        if not live or (i, live) in visited:
            continue
        visited.add((i, live))
        if i >= len(ops):
            return False
        op = ops[i]
        if branch := re.fullmatch(r'j[pr] (n?[zc],)?(\d+\$)', op):
            if branch[2] not in labels:
                return False
            pending.append((labels[branch[2]], live))
            if not branch[1]:
                continue
        elif op == 'ret':
            # BC must have been restored. DE may carry the result.
            if not void or live & set('bc'):
                return False
            continue
        elif re.fullmatch(r'\d+\$:|call _\w+', op):
            pass  # C arguments are on the stack. Assume no kills.
        elif op == 'pop bc':
            live = live - set('bc')
        elif re.fullmatch(r'(?:ldh?|lda|inc|dec|add|adc|sbc|cp|xor|or|and|push|rl) .+', op):
            args = op.split(' ', 1)[1].split('#')[0]
            if op.startswith('ld ') and ',' in args:
                dest, src = args.split(',', 1)
                if dest in ('b', 'c', 'd', 'e', 'bc', 'de'):
                    if live.intersection(src):
                        return False
                    live = live.difference(dest)
                    args = src
            if live.intersection(args):
                return False
        else:
            return False
        pending.append((i + 1, live))
    return True


def fold_register_layout(assembly, source):
    """Recolor short temporaries only after proving their old and new homes dead."""
    if not source or re.search(r'\b_*(?:asm|naked|interrupt|preserves_regs)_*\b', source):
        return assembly
    lines = assembly.splitlines(keepends=True)
    code = _instructions(lines)
    ops = [op for _, op in code]
    names = [op[:-1] for op in ops if re.fullmatch(r'\d+\$:', op)]
    if len({int(n[:-1]) for n in names}) != len(names):
        return assembly
    labels = {op[:-1]: i for i, op in enumerate(ops) if re.fullmatch(r'\d+\$:', op)}
    declarations = source.partition('{')[0]
    head = declarations.split(';')[-1].strip()
    if len(re.findall(r'\bnonbanked\s*\{', source)) != 1:
        return assembly
    void = bool(re.fullmatch(r'void\s+\w+\s*\([^()]*\)\s*nonbanked', head)
                and len([op for op in ops if op.endswith('_start:')]) == 1)

    def emit(i, *instructions):
        lines[code[i][0]] = ''.join('\t' + s.replace(' ', '\t', 1) + '\n' for s in instructions)

    for i, op in enumerate(ops):
        # E survives stack cleanup and the guard on its copy.
        if (op == 'ld e,b' and i >= 6 and ops[i-6] == 'ld b,e'
                and re.fullmatch(r'lda sp,\d+\(sp\)', ops[i-5])
                and ops[i-4] == 'ld a,b' and ops[i-3].startswith('cp #')
                and re.fullmatch(r'jp n?[cz],\d+\$', ops[i-2])
                and ops[i-1] == 'ld c,#0x00'):
            emit(i)
        if (i >= 2 and ops[i-2] == 'ld a,(hl)' and ops[i-1].startswith('add a,#')
                and ops[i:i+2] == ['ld b,a', 'ld (hl),b']
                and i+2 < len(ops) and ops[i+2].startswith('jp ')
                and _dead(ops, labels, i+2, 'bc', void)):
            emit(i, 'ld c,a')
            emit(i+1, 'ld (hl),c')
        # For a reversed pair with A == high, testing bit 15 can use
        # carry from adding the sign bias to the biased word. Invert the
        # branch. Require fresh HL, A, flags and DE on both successors.
        if (i and ops[i-1:i+5] == ['ld c,a', 'xor a,a', 'ld a,#0xFF', 'sbc a,b',
                                   'ld a,#0x7F', 'sbc a,c'] and i+12 < len(ops)
                and (guard := re.fullmatch(r'jp (n?c),(\d+\$)', ops[i+5]))
                and re.fullmatch(r'call _\w+', ops[i+6]) and ops[i+7] == guard[2]+':'
                and ops[i+8].startswith('ld hl,#') and ops[i+9] == 'ld c,(hl)'
                and ops[i+10].startswith('ld a,#') and ops[i+11] == 'add a,c'
                and _dead(ops, labels, i+8, 'de', void)):
            emit(i, 'ld e,b', 'xor a,#0x80', 'ld d,a', 'ld hl,#0x8000', 'add hl,de')
            for k in range(i+1, i+5):
                emit(k)
            condition = 'nc' if guard[1] == 'c' else 'c'
            emit(i+5, f'jp {condition},{guard[2]}')
        # Collapse a byte copied to both registers before a comparison.
        if (ops[i:i+4] == ['ld c,a', 'ld b,c', 'xor a,a', 'ld a,c']
                and _dead(ops, labels, i+4, 'c', void)):
            emit(i, 'ld b,a')
            emit(i+1)
            emit(i+3, 'ld a,b')
        # Keep a low byte in B when widening in place. The reversed pair
        # is only consumed by indirect loads/stores, via dead scratch DE.
        if (i >= 2 and ops[i-2] == 'ld a,b' and op == 'ld c,a'
                and re.fullmatch(r'add a,#0x[\da-fA-F]{2}', ops[i-1])
                and i+4 < len(ops) and ops[i+1] == 'ld a,#0x00'
                and re.fullmatch(r'adc a,#0x[\da-fA-F]{2}', ops[i+2])
                and ops[i+3:i+5] == ['ld b,a', 'ld a,(bc)']):
            j = i + 5
            while j < len(ops) and re.fullmatch(
                    r'lda hl,\d+\(sp\)|ld \(hl\),a|ld a,\(hl\)|xor a,#0x80|'
                    r'ld [de],a|ld a,[de]|sbc a,[de]', ops[j]):
                j += 1
            branch = re.fullmatch(r'jp n?[cz],(\d+\$)', ops[j]) if j < len(ops) else None
            if (branch and ops[j+1:j+4] == ['ld a,(hl)', 'ld (bc),a', branch[1]+':']
                    and _dead(ops, labels, i+5, 'de', void)
                    and _dead(ops, labels, j+3, 'bcde', void)):
                emit(i, 'ld b,a')
                emit(i+3, 'ld c,a')
                emit(i+4, 'ld e,b', 'ld d,c', 'ld a,(de)')
                emit(j+1, 'ld e,b', 'ld d,c', 'ld a,(hl)')
                emit(j+2, 'ld (de),a')
        if (op == 'ld c,e' and i+2 < len(ops)
                and re.fullmatch(r'lda hl,\d+\(sp\)', ops[i+1])
                and ops[i+2] == 'ld (hl),c' and _dead(ops, labels, i+3, 'c', void)):
            emit(i)
            emit(i+2, 'ld (hl),e')
        if (op == 'ld c,e' and i+3 < len(ops) and ops[i+1].startswith('ld de,#')
                and ops[i+2:i+4] == ['ld a,c', 'ld (de),a']
                and _dead(ops, labels, i+4, 'bc', void)):
            emit(i, 'ld b,e')
            emit(i+2, 'ld a,b')
        if (ops[i:i+3] == ['ld b,e', 'xor a,a', 'or a,b']
                and i+6 < len(ops) and re.fullmatch(r'jp n?z,\d+\$', ops[i+3])
                and ops[i+4].startswith('ld de,#') and ops[i+5:i+7] == ['ld a,(de)', 'ld c,a']
                and _dead(ops, labels, i+3, 'bc', void)):
            emit(i, 'ld c,e')
            emit(i+2, 'or a,c')
        if op == 'ld c,a':
            j = i+1
            while j < len(ops) and ops[j] == 'inc c':
                j += 1
            if (j > i+1 and j+4 < len(ops) and re.fullmatch(r'lda hl,\d+\(sp\)', ops[j])
                    and ops[j+1:j+5] == ['ld a,(hl)', 'push af', 'inc sp', 'ld a,c']
                    and _dead(ops, labels, j+5, 'bc', void)):
                emit(i, 'ld b,a')
                for k in range(i+1, j):
                    emit(k, 'inc b')
                emit(j+4, 'ld a,b')
    frame = _frame(ops, labels)
    body = source.partition('{')[2]
    if frame and not re.search(r'(?<!&)&(?!&)|\bvolatile\b', body):
        if not _compact(ops, frame, emit):
            _spill_input(ops, labels, frame, emit)
            _return_spills(ops, labels, frame, emit)
    return ''.join(lines)


def _frame(ops, labels):
    """Trace stack references in a single fixed frame. Reject escaped addresses,
    inconsistent joins, unknown SP effects and indirect control flow.
    """
    frames = [(i, int(m[1])) for i, op in enumerate(ops)
              if (m := re.fullmatch(r'lda sp,-(\d+)\(sp\)', op))]
    if len(frames) != 1:
        return
    begin, size = frames[0]
    if not 1 < size < 128 or ops.count('ret') != 1:
        return
    end = ops.index('ret') - 2
    if ops[end:end+2] != [f'lda sp,{size}(sp)', 'pop bc']:
        return
    # Each entry records the originating LDA, absolute slot and access kind.
    refs, bases, depths, edges = {}, {}, {}, {}
    pending = [(begin+1, 0, None)]
    seen = set()
    origins = {}
    while pending:
        i, depth, hl = state = pending.pop()
        if state in seen:
            continue
        seen.add(state)
        if (not begin < i <= end or depth < 0 or depth > 127
                or depths.setdefault(i, depth) != depth):
            return
        if i == end:
            if depth:
                return
            continue
        op = ops[i]
        if (origins.setdefault(i, hl) != hl and not op.startswith(('lda hl,', 'ld hl,#'))
                and not op.endswith(':') and not op.startswith(('jp ', 'jr '))):
            return
        edges[i] = [i+1]
        if m := re.fullmatch(r'j[pr] (n?[cz],)?(\d+\$)', op):
            if m[2] not in labels:
                return
            edges[i] = ([i+1] if m[1] else []) + [labels[m[2]]]
        elif m := re.fullmatch(r'lda hl,(\d+)\(sp\)', op):
            slot = int(m[1]) - depth
            if not 0 <= slot < size or int(m[1]) > 127:
                return
            bases[i] = slot
            hl = i, slot
        elif m := re.fullmatch(r'lda sp,(\d+)\(sp\)', op):
            depth -= int(m[1])
        elif op == 'inc sp':
            depth -= 1
        elif op.startswith('push '):
            if op == 'push hl' and hl:
                return
            depth += 2
        elif re.fullmatch(r'call _\w+|ld hl,#.+', op):
            hl = None
        elif op in ('inc hl', 'dec hl'):
            if hl:
                hl = hl[0], hl[1] + (1 if op == 'inc hl' else -1)
                if not 0 <= hl[1] < size:
                    return
        elif re.fullmatch(r'ld [lh],[abcde]', op):
            if hl and not (op.startswith('ld l,') and i+1 < end and
                           re.fullmatch(r'ld h,(?:[abcde]|#0x00)', ops[i+1])):
                return
            hl = None
        elif op == 'ld h,(hl)' and ops[i+1] == 'ld l,a':
            if hl:
                refs[i] = (*hl, 'read')
            hl = None
        elif re.fullmatch(r'ld \(hl\+?\),(?:[abcde]|#.+)|ld [abcde],\(hl\+?\)|'
                          r'(?:inc|dec|cp) \(hl\)|(?:or|add|sbc|xor) a,\(hl\)', op):
            if hl:
                if not 0 <= hl[1] < size:
                    return
                access = (*hl, 'write' if op.startswith('ld (') else 'read')
                if refs.setdefault(i, access) != access:
                    return
                if '(hl+)' in op:
                    hl = hl[0], hl[1]+1
            elif i in refs:
                return
        elif not re.fullmatch(r'\d+\$:|(?:ldh?|cp|xor|or|and|inc|dec|adc|sbc|add|rl) .+', op):
            return
        elif 'sp' in op.split('#')[0] or (hl and re.search(r'\b[hl]+\b', op.split('#')[0])):
            return
        pending.extend((j, depth, hl) for j in edges[i])
    if len(depths) == end-begin:
        return begin, end, size, bases, depths, refs, edges


def _unread(edges, refs, start, slot):
    pending = [start]
    seen = set()
    while pending:
        i = pending.pop()
        if i in seen:
            continue
        seen.add(i)
        if i in refs and refs[i][1] == slot:
            if refs[i][2] != 'write':
                return False
        else:
            pending.extend(edges.get(i, ()))
    return True


def _compact(ops, frame, emit):
    """Reuse a dead word's low byte for a later scalar in forward-only code."""
    begin, end, size, bases, depths, refs, edges = frame
    if size < 3 or any(j <= i for i in edges for j in edges[i]):
        return
    # SP adjustments and LD HL,SP+n can change carry. Require independent
    # producers before every carry consumer. PUSH AF must discard F.
    for i in range(begin+1, end):
        op = ops[i]
        if op == 'push af' and ops[i+1] != 'inc sp':
            return
        if op.startswith(('rl ', 'adc ', 'sbc ')) or re.match(r'j[pr] n?c,', op):
            j = i-1
            while j > begin and re.fullmatch(r'ld [abcde],.+', ops[j]):
                j -= 1
            if not ops[j].startswith(('cp ', 'add a,', 'xor a,', 'sbc a,', 'adc a,')):
                return
    # Any adjacent word followed by a single byte can share space.
    # All accesses must stay within the same relocated object, and the
    # word lifetime must end before the first write of the scalar.
    for scalar in range(2, size):
        low = scalar-2
        def region(slot):
            if slot < low:
                return 'before'
            if slot < scalar:
                return 'word'
            return 'byte' if slot == scalar else 'after'
        if any(region(bases[base]) != region(slot) for base, slot, _ in refs.values()):
            continue
        word = [i for i in refs if region(refs[i][1]) == 'word']
        uses = [i for i in refs if refs[i][1] == scalar]
        if (word and uses and _unread(edges, refs, begin+1, scalar)
                and max(word) < min(uses) and refs[min(uses)][2] == 'write'
                and {refs[i][1] for i in word} == {low, low+1}
                and any(base != i and bases[base] == low and slot == low+1
                        for i, (base, slot, _) in refs.items())):
            break
    else:
        return
    emit(begin, f'lda sp,-{size-1}(sp)')
    emit(end, f'lda sp,{size-1}(sp)')
    for i, base in bases.items():
        if base >= scalar:
            offset = depths[i] + (low if base == scalar else base-1)
            emit(i, f'lda hl,{offset}(sp)')
    return True


def _spill_input(ops, labels, frame, emit):
    """Move an arithmetic spill from result to input across a pointer reload."""
    _, end, _, bases, depths, refs, edges = frame
    for i, slot in bases.items():
        if (i < 3 or i+9 >= end or depths[i] or ops[i-3:i-1] != ['ld a,(de)', 'ld c,a']
                or not re.fullmatch(r'add a,#0x[\da-fA-F]{2}', ops[i-1])
                or ops[i+1] != 'ld (hl),a' or not ops[i+2].startswith('ld hl,#_')
                or ops[i+3:i+9] != ['ld e,(hl)', 'inc hl', 'ld d,(hl)', ops[i],
                                    'ld a,(hl)', 'ld (de),a']):
            continue
        branch = re.fullmatch(r'jp (\d+\$)', ops[i+9])
        if not branch or branch[1] not in labels:
            continue
        target = labels[branch[1]]
        # The loop replaces HL and flags before use. Neither private slot
        # can be read again before a write. C is scratch on every path.
        if (target+1 not in bases or not _dead(ops, labels, target, 'c', False)
                or not _unread(edges, refs, target, slot)
                or not (free := [k for k in sorted(set(bases.values())) if k != slot
                                 and _unread(edges, refs, target, k)])):
            continue
        emit(i-2, f'lda hl,{free[0]}(sp)', 'ld (hl),a', 'ld a,(hl)')
        emit(i, 'ld c,a')
        emit(i+1)
        emit(i+6)
        emit(i+7)


def _return_spills(ops, labels, frame, emit):
    """Use a private memory home instead of staging byte arguments in C."""
    _, end, _, bases, depths, refs, _ = frame
    for i, (_, slot, kind) in refs.items():
        if kind != 'write' or depths[i] or ops[i] != 'ld (hl),a':
            continue
        # One AF push below SP cannot alias the just-written local.
        if (i+7 < end and ops[i+1] == 'ld c,a' and ops[i+2].startswith('ld a,#')
                and ops[i+3:i+8] == ['push af', 'inc sp', 'ld a,c', 'push af', 'inc sp']
                and _dead(ops, labels, i+6, 'c', False)):
            emit(i+1)
            emit(i+5, 'ld a,(hl)')
    for i, dest in bases.items():
        if (depths[i] or ops[i+1:i+3] != ['ld c,a', 'ld (hl),c']
                or ops[i-2:i] != ['dec hl', 'ld (hl),a']
                or i-1 not in refs or not _dead(ops, labels, i+3, 'c', False)):
            continue
        mask = re.fullmatch(r'and a,#0x([\da-fA-F]{2})', ops[i-3])
        j = i-3
        while j > 0 and ops[j-1] == 'rl a':
            j -= 1
        # The rotate chain shifts the incoming carry into the masked-out
        # low bits. The added intermediate store cannot escape or be read.
        if (j < 4 or not mask or not 0 < i-3-j < 8 or int(mask[1], 16) & ((1 << (i-3-j))-1)
                or ops[j-2:j] != ['ld c,e', 'ld a,c'] or j-4 not in refs
                or ops[j-4] != 'ld (hl),e' or not ops[j-3].startswith('lda sp,')
                or depths[j] or refs[i-1][1] == dest):
            continue
        emit(j-2, 'ld a,e', ops[i], 'ld (hl),a')
        emit(j-1)
        emit(i-2, f'lda hl,{refs[i-1][1]}(sp)')
        emit(i+1)
        emit(i+2, 'ld (hl),a')
