import re
import unittest

from a_reloads import (fold_conditional_a_reloads, fold_dead_byte_reloads,
                       fold_local_reloads, fold_stack_hram_reloads, fold_transfer_reloads,
                       fold_dead_wram_stores, fold_wram_reloads, fold_zero_test_reloads)


def execute(source, value):
    code = [re.sub(r'\s+', ' ', line.split(';', 1)[0].strip())
            for line in source.splitlines() if line.split(';', 1)[0].strip()]
    labels = {line[:-1]: i for i, line in enumerate(code) if line.endswith(':')}
    accumulator, pc = 0, 0
    zero = subtract = half = carry = False
    for _ in range(30):
        line = code[pc]
        if line == 'ret':
            return accumulator, value, (zero, subtract, half, carry)
        if line == 'ld a,c':
            accumulator = value
        elif line.startswith('cp a,#'):
            operand = int(line[6:], 0)
            zero, subtract = accumulator == operand, True
            half, carry = (accumulator & 15) < (operand & 15), accumulator < operand
        elif line.startswith('jp '):
            condition, target = line[3:].split(',')
            if {'z': zero, 'nz': not zero, 'c': carry, 'nc': not carry}[condition]:
                pc = labels[target]
                continue
        elif not line.endswith(':'):
            raise AssertionError('unsupported instruction: ' + line)
        pc += 1
    raise AssertionError('unexpected loop')


class AccumulatorReloadTests(unittest.TestCase):
    def source(self, condition='z', label='00113$:\n', operand=2):
        return (f'ld a,c ; 2\ncp a,#{hex(operand)}\njp {condition},00120$\n'
                f'{label}ld a,c ; 2\ncp a,#0x03\n00120$:\nret\n')

    def test_all_values_conditions_and_comparison_edges(self):
        for condition in ('z', 'nz', 'c', 'nc'):
            for operand in (0, 1, 0x40, 0xff):
                source = self.source(condition, operand=operand)
                folded = fold_conditional_a_reloads(source)
                self.assertEqual(folded.count('ld a,c'), 1)
                for value in range(256):
                    self.assertEqual(execute(source, value), execute(folded, value))

    def test_adjacent_comparisons_and_idempotence(self):
        source = self.source().replace('00120$:\nret',
                    'jp z,00120$\n00114$:\nld a,c\ncp a,#0x04\n00120$:\nret')
        folded = fold_conditional_a_reloads(source)
        self.assertEqual(folded.count('ld a,c'), 1)
        self.assertEqual(fold_conditional_a_reloads(folded), folded)
        for value in range(256):
            self.assertEqual(execute(source, value), execute(folded, value))

    def test_extra_references_and_duplicate_labels_are_barriers(self):
        for extra in ('jp 00113$', 'call 00113$', '.dw 00113$',
                      'ld hl,#00113$', '00113$:'):
            source = self.source() + extra + '\n'
            self.assertEqual(fold_conditional_a_reloads(source), source)

    def test_other_effects_are_barriers(self):
        for effect in ('inc c', 'inc a', 'call _helper', '.db 0', 'ld (hl),a'):
            source = self.source().replace('00113$:', effect + '\n00113$:')
            self.assertEqual(fold_conditional_a_reloads(source), source)

    def test_public_label_and_different_register_are_barriers(self):
        source = self.source(label='_public:\n')
        self.assertEqual(fold_conditional_a_reloads(source), source)
        source = self.source().replace('00113$:\nld a,c', '00113$:\nld a,b')
        self.assertEqual(fold_conditional_a_reloads(source), source)

    def test_unlabelled_path_and_comments(self):
        source = self.source(label='; no label\n')
        self.assertEqual(fold_conditional_a_reloads(source).count('ld a,c'), 1)

    def test_zero_switch(self):
        source = self.source().replace('cp a,#0x2', 'or a,a')
        self.assertEqual(fold_conditional_a_reloads(source).count('ld a,c'), 1)
        for op in ('or a,c', 'xor a,a', 'or a,a\ncall _f', 'or a,a\ninc c'):
            changed = source.replace('or a,a', op)
            self.assertEqual(fold_conditional_a_reloads(changed), changed)


class FallthroughTests(unittest.TestCase):
    masked = 'and a,#0x0F\nld c,a\nld a,c\nor a,a\n'
    stack = 'lda hl,2(sp)\nld a,(hl)\ncp a,#0x10\njp nc,00120$\nld a,(hl)\n'

    def test_bit_fallthrough(self):
        for bit in range(8):
            for cond in ('z', 'nz'):
                guard = f'bit {bit},a\njp {cond},007$\n'
                for start, reload in [('lda hl,4(sp)\nld a,(hl)\n', 'ld a,(hl)\n'),
                                      ('ld b,c\nld a,b\n', 'ld a,c\n'),
                                      ('ld e,h\nld a,e\n', 'ld a,h\n')]:
                    prefix = start + guard
                    tail = 'push af\n007$:\nret\n'
                    self.assertEqual(fold_conditional_a_reloads(prefix + reload + tail),
                                     prefix + tail)
        for old, new in [('ld b,c', 'ld b,d'), ('ld a,b', 'ld a,e'),
                         ('bit 3,a', 'res 3,a'), ('jp z,', 'jp '), ('ld a,c', 'ld a,d')]:
            source = 'ld b,c\nld a,b\nbit 3,a\njp z,007$\nld a,c\n'.replace(old, new)
            self.assertEqual(fold_conditional_a_reloads(source), source)

    def test_split_immediates(self):
        for pair in ('ld b,#0x72\nld c,#0x6f\n', 'ld e,#0xff\nld d,#0x00\n'):
            prefix = self.stack.removesuffix('ld a,(hl)\n') + pair
            self.assertEqual(fold_conditional_a_reloads(prefix + 'ld a,(hl)\npush af'),
                             prefix + 'push af')
            for op in ('ld a,#0x01', 'ld l,#0x01', 'ld (hl),a', 'ld b,(hl)'):
                asm = prefix.replace(pair.splitlines()[0], op) + 'ld a,(hl)\n'
                self.assertEqual(fold_conditional_a_reloads(asm), asm)

    def test_symbolic_split_setup(self):
        prefix = self.stack.removesuffix('ld a,(hl)\n')
        for pair in ('ld b,#<_table\nld c,#>_table\n', 'ld e,#>_ptr\nld d,#<_ptr\n'):
            source = prefix + pair + 'ld a,(hl)\npush af\n'
            self.assertEqual(fold_conditional_a_reloads(source), prefix + pair + 'push af\n')
            for op in ('ld a,#<_table', 'ld h,#>_table', 'ld (hl),a', 'ld c,#<.',
                       'ld c,#>_ptr+1', 'call _f', '00120$:', 'jp 00120$'):
                for line in pair.splitlines():
                    changed = source.replace(line, op)
                    self.assertEqual(fold_conditional_a_reloads(changed), changed)

    def test_spilled_byte_survives_cleanup_and_compare(self):
        for cleanup in ('', 'lda sp,2(sp)\n', 'add sp,#1\n', 'add sp,2\n'):
            for reg in 'bcde':
                prefix = (f'lda hl,2(sp)\nld (hl),{reg}\n{cleanup}ld a,{reg}\n'
                          'cp #0x05\njp nc,00108$\n')
                tail = 'jp 00109$\n00108$:\nret\n'
                for dest in 'bcdel':
                    source = prefix + f'ld {dest},(hl)\n' + tail
                    expected = prefix + f'\tld\t{dest},a\n' + tail
                    self.assertEqual(fold_conditional_a_reloads(source), expected)
                    self.assertEqual(fold_conditional_a_reloads(expected), expected)

    def test_reloaded_spill_keeps_pre_compare_read(self):
        prefix = 'lda hl,0(sp)\nld (hl),a\nld a,(hl)\ncp #0x10\njp nc,007$\n'
        source = prefix + 'ld a,(hl)\n007$:\nret\n'
        self.assertEqual(fold_conditional_a_reloads(source), prefix + '007$:\nret\n')
        for bad in ('ld hl,#_port', 'lda hl,-1(sp)', 'lda hl,128(sp)'):
            changed = source.replace('lda hl,0(sp)', bad)
            self.assertEqual(fold_conditional_a_reloads(changed), changed)

    def test_spill_proof_stops_at_barriers(self):
        source = ('lda hl,1(sp)\nld (hl),e\nlda sp,1(sp)\nld a,e\n'
                  'cp #0x05\njp nc,00108$\nld c,(hl)\n')
        for old, new in [('hl,1', 'hl,128'), ('hl,1', 'hl,0'), ('sp,1', 'sp,2'),
                         ('sp,1', 'sp,-1'), ('(hl),e', '(hl+),e'), ('a,e', 'a,d'),
                         ('cp', 'sub'), ('jp nc,', 'jp '), ('c,(hl)', 'c,(hl+)')]:
            changed = source.replace(old, new)
            self.assertEqual(fold_conditional_a_reloads(changed), changed)
        lines = source.splitlines(True)
        for gap in range(1, len(lines)):
            for op in ('call _f', '00108$:', 'jr z,007$', 'jp 007$', 'ret', '.db 0',
                       'inc hl', 'inc e', 'inc a', 'push af', 'ld (de),a'):
                changed = ''.join(lines[:gap] + [op + '\n'] + lines[gap:])
                self.assertEqual(fold_conditional_a_reloads(changed), changed)

    def test_saved_byte_across_fallthrough_pointer_load(self):
        setup = 'lda hl,0(sp)\nld e,(hl)\ninc hl\nld d,(hl)\n'
        for reg in 'bc':
            for copy in (f'ld {reg},a', f'ld a,{reg}'):
                prefix = f'{copy}\ncp a,#0x80\njp z,009$\n007$:\n'
                tail = 'ld (de),a\n009$:\nret\n'
                source = prefix + setup + f'ld a,{reg}\n' + tail
                expected = prefix + setup + tail
                self.assertEqual(fold_conditional_a_reloads(source), expected)
                for ref in ('jp 007$', '.dw 7$', 'call 0007$', '007$:'):
                    self.assertEqual(fold_conditional_a_reloads(source + ref), source + ref)
                for op in ('call _f', 'jp 009$', 'jr nz,008$', '008$:', 'inc a',
                           f'inc {reg}', 'pop bc', 'ld a,(hl)', '.db 0'):
                    changed = source.replace('inc hl', op + '\ninc hl')
                    self.assertEqual(fold_conditional_a_reloads(changed), changed)
        for reg in 'dehl':
            source = f'ld a,{reg}\ncp #0x01\njp z,009$\n' + setup + f'ld a,{reg}\n'
            self.assertEqual(fold_conditional_a_reloads(source), source)

    def test_mask_preserves_save_and_test(self):
        source = self.masked.replace('ld a,c', '; copy\nld a,c')
        self.assertEqual(fold_conditional_a_reloads(source), source.replace('ld a,c\n', ''))
        for change in ('ld b,a', 'ld a,c', 'ld c,b'):
            source = self.masked.replace('ld c,a', change)
            self.assertEqual(fold_conditional_a_reloads(source), source)

    def test_stack_fallthrough(self):
        for offset in (0, 2, 127):
            for cond in ('z', 'nz', 'c', 'nc'):
                prefix = (f'lda hl,{offset}(sp)\nld a,(hl)\ncp a,#0x10\n'
                          f'jp {cond},00120$\n; fallthrough\n')
                for setup in ('', 'ld de,#_array + 0\n', 'ld bc,#0x0123\n'):
                    for use, result in [('ld a,(hl)\n', ''), ('ld l,(hl)\n', '\tld\tl,a\n')]:
                        source = prefix + setup + use + '00120$:\nret\n'
                        expected = prefix + setup + result + '00120$:\nret\n'
                        self.assertEqual(fold_conditional_a_reloads(source), expected)
                        self.assertEqual(fold_conditional_a_reloads(expected), expected)

    def test_staged_stack_bit_preserves_both_copies_and_taken_edge(self):
        for src, tmp in (('e', 'c'), ('b', 'd'), ('c', 'b'), ('d', 'e')):
            for offset, cleanup in ((0, ''), (7, 'lda sp,1(sp)\n'), (127, 'add sp,#127\n')):
                for bit, cond in ((7, 'z'), (0, 'nz')):
                    prefix = (f'lda hl,{offset}(sp)\nld (hl),{src}\n' + cleanup
                              + f'ld {tmp},{src}\n; cast\nld a,{tmp}\nbit {bit}, a\n'
                                f'jp {cond}, 001$\n')
                    tail = f'and a,#0x7F\nld (hl),a\n001$:\nld a,{tmp}\nret\n'
                    for setup in (prefix, prefix.replace(f'ld {tmp},{src}', f'ld {tmp},(hl)')):
                        source = setup + 'ld a,(hl)\n' + tail
                        result = fold_conditional_a_reloads(source)
                        self.assertEqual(result, setup + tail)
                        self.assertEqual(fold_conditional_a_reloads(result), result)

    def test_staged_stack_bit_requires_surviving_slot_and_unbroken_copies(self):
        source = ('lda hl,7(sp)\nld (hl),e\nlda sp,1(sp)\nld c,e\nld a,c\n'
                  'bit 7,a\njp z,001$\nld a,(hl)\n')
        for old, new in (
                ('7(sp)', '128(sp)'), ('7(sp)', '-1(sp)'), ('lda hl,7(sp)', 'ld hl,#_io'),
                ('1(sp)', '8(sp)'), ('1(sp)', '-1(sp)'), ('(hl),e', '(hl+),e'),
                ('(hl),e', '(hl),d'), ('ld c,e', 'ld c,d'), ('ld a,c', 'ld a,b'),
                ('ld c,e\nld a,c', 'ld l,e\nld a,l'), ('bit 7,a', 'bit 7,c'),
                ('bit 7,a', 'rl a'), ('jp z,001$', 'jp 001$'), ('001$', '_other'),
                ('ld a,(hl)', 'ld a,(hl+)')):
            changed = source.replace(old, new, 1)
            self.assertEqual(fold_conditional_a_reloads(changed), changed)
        ops = source.splitlines(True)
        for i in range(1, len(ops)):
            for gap in ('2$:', '_entry:', 'jp 1$', 'jr nz,2$', 'call _f', 'ret',
                        'inc hl', 'pop de', 'ld (hl),b', 'inc c', 'xor a,a', '.db 0'):
                changed = ''.join(ops[:i] + [gap + '\n'] + ops[i:])
                self.assertEqual(fold_conditional_a_reloads(changed), changed)
        for i in range(len(ops)):
            truncated = ''.join(ops[:i])
            self.assertEqual(fold_conditional_a_reloads(truncated), truncated)

    def test_every_gap_is_guarded(self):
        for body in (self.masked, self.stack, self.stack.removesuffix('ld a,(hl)\n') + 'ld de,#_base\nld l,(hl)\n',
                     self.stack.replace('cp a,#0x10', 'bit 4,a'),
                     'ld b,c\nld a,b\nbit 3,a\njp z,007$\nld a,c\n'):
            ops = body.splitlines(True)
            for gap in range(1, len(ops)):
                for barrier in ('00120$:', '_entry:', '.db 0', 'call _f', 'jp 00120$',
                                'jr z,00120$', 'ret', 'inc a', 'inc hl', 'ld c,b',
                                'ld (hl),a', 'pop af', 'push bc', 'ld hl,#_other'):
                    source = ''.join(ops[:gap] + [barrier + '\n'] + ops[gap:])
                    expected = source
                    if gap == 1 and ops[0].startswith('lda hl,') and barrier == 'ld (hl),a':
                        # The following load establishes fresh equality after the store.
                        last = '\tld\tl,a\n' if ops[-1] == 'ld l,(hl)\n' else ''
                        expected = source.removesuffix(ops[-1]) + last
                    self.assertEqual(fold_conditional_a_reloads(source), expected)

    def test_stack_proof_required(self):
        for before, after in [('lda hl,2(sp)', x) for x in
                              ('', 'ld hl,#_port', 'lda hl,128(sp)', 'lda hl,-1(sp)')] + [
                ('cp a,#0x10', 'sub a,#0x10'), ('jp nc,00120$', 'jp 00120$'),
                ('jp nc,00120$', 'jp nc,_other'), ('ld a,(hl)', 'ld a,(hl+)')]:
            source = self.stack.replace(before, after, 1)
            self.assertEqual(fold_conditional_a_reloads(source), source)


class WramReloadTests(unittest.TestCase):
    setup = 'ld hl,#_byte + 0\n'
    read = 'ld a,(hl)\n'
    store = 'ld (hl),a\n'
    guard = 'cp a,#0x03\njp z,00102$\n00103$:\n'
    symbols = {'byte': 0xc000}

    def test_guarded_sum_only_elides_intermediate_memory_traffic(self):
        for guard in ('or a,(hl)\njp nz,019$\n' + self.read,
                      self.read + self.guard,
                      self.read + 'cp #0xFF\njp nc, 019$\n'):
            prefix = self.setup + guard + 'add a,#0xE0\n'
            tail = '; flags\nand a,#0x60\n' + self.store + 'push af\n'
            for reload in ('', self.read):
                source = prefix + self.store + reload + tail
                expected = prefix + tail
                for symbols in (self.symbols, {'_byte': 0xcfff}):
                    self.assertEqual(fold_dead_wram_stores(source, symbols), expected)
                    self.assertEqual(fold_dead_wram_stores(expected, symbols), expected)

    def test_guarded_sum_rejects_other_entries_and_clobbers(self):
        source = (self.setup + self.read + self.guard + 'add a,#0x20\n' +
                  self.store + self.read + 'and a,#0x60\n' + self.store)
        for ref in ('jp 00103$', 'jr nz,103$', '.dw 0103$', '103$:'):
            asm = source + ref + '\n'
            self.assertEqual(fold_dead_wram_stores(asm, self.symbols), asm)
        ops = source.splitlines(True)
        for i in range(1, len(ops)):
            for gap in ('call _f', 'ret', 'jp 003$', 'jr z,003$', '_entry::', '.db 0',
                        'inc hl', 'ld l,a', 'pop hl', 'ld (de),a', 'inc a'):
                asm = ''.join(ops[:i] + [gap + '\n'] + ops[i:])
                self.assertEqual(fold_dead_wram_stores(asm, self.symbols), asm, asm)
        for symbols in ({}, {'byte': 0xd000}, {'byte': 0xc000, '_byte': 0xc001}):
            self.assertEqual(fold_dead_wram_stores(source, symbols), source)

    def test_dead_sum_keeps_add_copy_mask_and_final_store(self):
        for reg in 'abcde':
            add = self.read + 'add a,#0xe0\n' if reg == 'a' else f'add a,(hl)\nld {reg},a\n'
            tail = '; mask\nand a,#0x60\n' + self.store + f'push af\nsrl {reg}\n'
            expected = self.setup + add + tail
            for read in ('', self.read):
                source = self.setup + add + f'ld (hl),{reg}\n' + read + tail
                for symbols in (self.symbols, {'_byte': 0xcfff}):
                    self.assertEqual(fold_dead_wram_stores(source, symbols), expected)
                    forwarded = fold_wram_reloads(source, symbols)
                    self.assertEqual(fold_dead_wram_stores(forwarded, symbols), expected)
            self.assertEqual(fold_dead_wram_stores(expected, self.symbols), expected)

    def test_dead_sum_requires_unambiguous_fixed_wram(self):
        source = self.setup + self.read + 'add a,#0x20\n' + self.store + 'and a,#0x60\n' + self.store
        for symbols in ({}, {'byte': 0xbfff}, {'byte': 0xd000}, {'byte': 0xff80},
                        {'_byte': 0xc000, 'byte': 0xff00}):
            self.assertEqual(fold_dead_wram_stores(source, symbols), source)
        for prefix in ('_byte::', '_byte = 0xff00', '_byte .equ 0xff00'):
            asm = prefix + '\n' + source
            self.assertEqual(fold_dead_wram_stores(asm, self.symbols), asm)
        asm = source.replace('+ 0', '+ 1')
        self.assertEqual(fold_dead_wram_stores(asm, self.symbols), asm)

    def test_dead_sum_requires_exact_uninterrupted_overwrite(self):
        source = self.setup + 'add a,(hl)\nld c,a\nld (hl),c\n' + self.read + 'and a,#0x03\n' + self.store
        ops = source.splitlines(True)
        for gap in range(1, len(ops)):
            for op in ('call _f', 'jp z,001$', 'jr 001$', '001$:', '_entry::', '.db 0',
                       'inc hl', 'ld h,a', 'inc a', 'inc c', 'ld (de),a', 'ld b,(hl)'):
                asm = ''.join(ops[:gap] + [op + '\n'] + ops[gap:])
                self.assertEqual(fold_dead_wram_stores(asm, self.symbols), asm, asm)
        for old, new in (('ld (hl),c', 'ld (hl),b'), ('ld c,a', 'ld h,a'),
                         ('and a,#0x03', 'and a,(hl)'), (self.store, ''),
                         (self.store, 'ld (de),a\n'), (self.read, 'ld a,(hl+)\n')):
            asm = source.replace(old, new)
            self.assertEqual(fold_dead_wram_stores(asm, self.symbols), asm)

    def test_private_sum_reread_keeps_copy_and_store(self):
        for reg in 'bcde':
            prefix = self.setup + f'add a,(hl)\nld {reg},a\nld (hl),{reg}\n'
            tail = f'and a,#0x03\nld (hl),a\nsrl {reg}\n'
            source = prefix + self.read + tail
            self.assertEqual(fold_wram_reloads(source, self.symbols), prefix + tail)
            for address in (0xbfff, 0xd000, 0xff00):
                self.assertEqual(fold_wram_reloads(source, {'byte': address}), source)
            for wrong in ('', 'ld (hl),h\n', f'ld (hl+),{reg}\n'):
                asm = source.replace(f'ld (hl),{reg}\n', wrong)
                self.assertEqual(fold_wram_reloads(asm, self.symbols), asm)
            ops = source.splitlines(True)
            for gap in range(1, 5):
                for op in ('call _f', 'jp z,001$', 'jr 001$', '001$:', '.db 0',
                           'inc hl', 'ld h,a', 'inc a', f'inc {reg}', 'ld (de),a'):
                    asm = ''.join(ops[:gap] + [op + '\n'] + ops[gap:])
                    self.assertEqual(fold_wram_reloads(asm, self.symbols), asm)

    def test_guarded_update_requires_uninterrupted_fixed_pointer(self):
        for guard in ('sub a,(hl)\nld c,a\ncp a,#0x10\njp c,002$\n',
                      'sbc a,(hl)\njp nc,003$\n'):
            prefix = self.setup + guard + self.read + 'add a,#0xf0\n' + self.store
            tail = 'and a,#0xf0\n'
            source = prefix + self.read + tail
            self.assertEqual(fold_wram_reloads(source, self.symbols), prefix + tail)
            for address in (0xbfff, 0xd000, 0xff00):
                self.assertEqual(fold_wram_reloads(source, {'byte': address}), source)
            for change in (guard.replace('jp ', 'call '), 'jp 002$\n', guard + '002$:\n'):
                asm = source.replace(guard, change)
                self.assertEqual(fold_wram_reloads(asm, self.symbols), asm)
            ops = source.splitlines(True)
            for gap in range(1, len(ops) - 1):
                for barrier in ('call _f', 'jp 002$', '001$:', 'ld h,a', 'inc hl',
                                'ld (de),a', 'pop hl', '.db 0'):
                    asm = ''.join(ops[:gap] + [barrier + '\n'] + ops[gap:])
                    self.assertEqual(fold_wram_reloads(asm, self.symbols), asm, asm)

    def test_chained_comparisons_keep_flags_and_labels(self):
        for condition in ('z', 'nz', 'c', 'nc'):
            prefix = self.setup + self.read + self.guard
            test = f'or a,a\njp {condition}, 00102$\n; fallthrough\n'
            source = prefix + self.read + test + '\tld\ta,(hl) ; reload\n00102$:\nret'
            expected = prefix + test + '00102$:\nret'
            self.assertEqual(fold_wram_reloads(source, self.symbols), expected)
            self.assertEqual(fold_wram_reloads(expected, self.symbols), expected)

    def test_repeated_pointer_requires_same_setup_and_read(self):
        prefix = self.setup + self.read + self.guard.replace('cp a,#0x03', 'or a,a')
        source = prefix + self.setup + self.read
        self.assertEqual(fold_wram_reloads(source, self.symbols), prefix)
        for tail in (self.setup, self.setup + 'ld a,(hl+)', 'ld hl,#_other\n' + self.read,
                     'call _f\n' + self.setup + self.read, self.setup + '1$:\n' + self.read):
            self.assertEqual(fold_wram_reloads(prefix + tail, self.symbols), prefix + tail)

    def test_store_and_update_preserve_write_and_flags(self):
        for update in ('', self.read + 'add a,#0x10\n', self.read + 'dec a\n'):
            prefix = self.setup + update + self.store
            for use in ('and a,#0x0F', 'cp #0x80', 'push af', 'or a,a'):
                self.assertEqual(fold_wram_reloads(prefix + self.read + use, {'_byte': 0xcfff}),
                                 prefix + use)

    def test_register_updates_require_the_write_back(self):
        for op in ('add', 'sub', 'and', 'or', 'xor'):
            for reg in 'bcde':
                prefix = self.setup + self.read + f'{op} a,{reg}\n'
                tail = self.read + 'push af\n'
                self.assertEqual(fold_wram_reloads(prefix + self.store + tail, self.symbols),
                                 prefix + self.store + 'push af\n')
                for wrong in ('', 'ld (hl+),a\n', 'ld (hl),b\n'):
                    source = prefix + wrong + tail
                    self.assertEqual(fold_wram_reloads(source, self.symbols), source)

    def test_register_store_across_cleanup(self):
        for reg in 'bcde':
            for cleanup in ('lda sp,3(sp)', 'add sp,#1', 'add sp,3'):
                prefix = self.setup + f'ld (hl),{reg}\n{cleanup}\n'
                tail = 'cp #0xff\n'
                self.assertEqual(fold_wram_reloads(prefix + self.read + tail, self.symbols),
                                 prefix + f'\tld\ta,{reg}\n' + tail)

    def test_guarded_register_read_only_on_direct_fallthrough(self):
        for reg in 'bcde':
            for cond in ('nc', 'c', 'nz', 'z'):
                prefix = self.setup + self.read + f'cp #0x04\njp {cond},001$\n'
                tail = 'push af\n001$:\nret\n'
                source = prefix + f'ld {reg},(hl)\n' + tail
                self.assertEqual(fold_wram_reloads(source, self.symbols),
                                 prefix + f'\tld\t{reg},a\n' + tail)
                for change in ('jp 001$', 'call _f', 'jr nz,001$', 'jp z,_other'):
                    asm = source.replace(f'jp {cond},001$', change)
                    self.assertEqual(fold_wram_reloads(asm, self.symbols), asm)

    def test_register_forwarding_barriers(self):
        for body in (self.read + 'and a,b\n' + self.store + self.read,
                     'ld (hl),e\nlda sp,3(sp)\n' + self.read,
                     self.read + 'cp #0x04\njp nc,001$\nld c,(hl)\n'):
            source = self.setup + body
            for address in (0xbfff, 0xd000, 0xff00, 0xff80):
                self.assertEqual(fold_wram_reloads(source, {'byte': address}), source)
            local = '_byte = 0xff00\n' + source
            self.assertEqual(fold_wram_reloads(local, self.symbols), local)
            ops = source.splitlines(True)
            for gap in range(1, len(ops)):
                for barrier in ('001$:', '_other:', 'call _f', 'jp 001$', 'ret', '.db 0',
                                'inc hl', 'ld l,c', 'ld (de),a', 'ld e,b', 'pop de',
                                'pop af', 'ld a,e', 'inc (hl)'):
                    asm = ''.join(ops[:gap] + [barrier + '\n'] + ops[gap:])
                    self.assertEqual(fold_wram_reloads(asm, self.symbols), asm, asm)

    def test_require_external_fixed_wram(self):
        for body in (self.store, self.read + self.guard):
            source = self.setup + body + self.read
            for address in (-1, 0xbfff, 0xd000, 0xe000, 0xff00, 0xff80, 0x1c000):
                for symbols in ({}, {'byte': address}, {'byte': 0xc000, '_byte': address}):
                    self.assertEqual(fold_wram_reloads(source, symbols), source)
            for definition in ('_byte:', '_byte::', '_byte = 0xff00', '_byte .equ 0xff00'):
                asm = source + definition
                self.assertEqual(fold_wram_reloads(asm, self.symbols), asm)
            for pointer in ('#_byte + 1', '#_byte + .', '#_unknown', '#0xff00'):
                asm = source.replace('#_byte + 0', pointer)
                self.assertEqual(fold_wram_reloads(asm, self.symbols), asm)

    def test_possible_entry_and_different_control_flow(self):
        source = self.setup + self.read + self.guard + self.read
        for reference in ('jp 103$', 'jr nz,00103$', '.dw 000103$', '00103$:', 'ld de,#103$'):
            asm = source + reference
            self.assertEqual(fold_wram_reloads(asm, self.symbols), asm)
        for old, new in [('00103$:', '_public:'), ('00102$', '103$'), ('jp z,', 'jp '),
                         ('cp a,#0x03', 'sub a,#0x03'), ('cp a,#0x03', 'or a,c'),
                         ('ld a,(hl)', 'ld a,(hl+)')]:
            asm = source.replace(old, new, 1)
            self.assertEqual(fold_wram_reloads(asm, self.symbols), asm)

    def test_barriers_at_every_gap(self):
        for body in (self.read + self.guard, self.read + 'add a,#0x01\n' + self.store):
            ops = (self.setup + body + self.read).splitlines()
            for gap in range(1, len(ops)):
                for barrier in ('_entry:', '007$:', 'call _f', 'ret', 'jp 10$', 'jr z,11$',
                                'ld (hl),b', 'ld (de),a', 'inc hl', 'pop af', 'ld h,b',
                                'ld a,c', 'xor a,a', 'inc (hl)', '.db 0'):
                    asm = '\n'.join(ops[:gap] + [barrier] + ops[gap:])
                    self.assertEqual(fold_wram_reloads(asm, self.symbols), asm, asm)


class GuardAndSpillTests(unittest.TestCase):
    def test_masked_switch_chain(self):
        prefix = 'and a,#0x0F\nld c,a\n'
        tests = ['or a,a\njp z,001$\n', 'cp a,#0x02\njp nc,002$\n']
        copy = 'ld a,c\n'
        source = prefix + copy + copy.join(tests) + copy + 'push bc\n'
        expected = prefix + ''.join(tests) + 'push bc\n'
        self.assertEqual(fold_conditional_a_reloads(source), expected)
        self.assertEqual(fold_conditional_a_reloads(expected), expected)
        for barrier in ('001$:', '_entry:', 'call _f', 'jp 003$', 'inc c',
                        'pop bc', 'ld a,b', 'xor a,a', '.db 0'):
            body = tests[0] + barrier + '\n' + copy
            self.assertEqual(fold_conditional_a_reloads(prefix + copy + body),
                             prefix + body)

    def test_dead_saves_require_overwrite_before_use(self):
        for reg in 'bc':
            save = f'ld {reg},a\n'
            mask = 'and a,#0x3F\n'
            self.assertEqual(fold_local_reloads(save + f'ld a,{reg}\n' + mask + save),
                             mask + save)
            for body in ('ld hl,#_value + 0\nsub a,(hl)\n', 'ld (de),a\n', mask):
                overwrite = f'ld {reg},(hl)\n'
                source = save + body + overwrite
                self.assertEqual(fold_local_reloads(source), body + overwrite)
                self.assertEqual(fold_local_reloads(save + body), save + body)
                self.check_gaps(fold_local_reloads, source,
                                ('push bc', 'add hl,bc', 'ld (bc),a', f'inc {reg}',
                                 f'ld (hl),{reg}', f'sub a,{reg}'))

    def test_literal_through_adjacent_slot_load(self):
        for reg, other in ('bc', 'cb', 'de', 'ed'):
            load = f'ld {reg},#0x00\n'
            pair = 'bc' if reg in 'bc' else 'de'
            for step in ('inc hl', 'dec hl'):
                body = f'add hl,{pair}\nld (hl),a\n{step}\nld {other},(hl)\n'
                source = load + body + load
                self.assertEqual(fold_local_reloads(source), load + body)
                self.check_gaps(fold_local_reloads, source,
                                (f'ld {reg},(hl)', f'inc {reg}', f'ld {reg},h',
                                 f'pop {pair}'))
                changed = load + body + f'ld {reg},#0x01\n'
                self.assertEqual(fold_local_reloads(changed), changed)

    guard = ('ld c,e\nlda sp,1(sp)\nxor a,a\nld a,#0x03\n'
             'sbc a,c ; 2\njp c,00105$\nld e,c\n')
    spill = ('lda hl,7(sp)\nld a,(hl)\ncp #0x10\nld a,#0x00\nrla\n'
             'dec hl\nld (hl),a\nxor a,a\nor a,(hl)\n')

    def check_gaps(self, fold, source, extra):
        lines = source.splitlines(keepends=True)
        for i in range(1, len(lines)):
            for op in ('001$:', '_entry:', 'call _f', 'jp z,002$', 'jr 003$',
                       'ret', '.db 0') + extra:
                changed = ''.join(lines[:i] + [op + '\n'] + lines[i:])
                self.assertEqual(fold(changed), changed, changed)

    def test_switch_fallthrough(self):
        for bound in ('00', '03', 'FF'):
            source = self.guard.replace('0x03', '0x' + bound) + 'ld d,#0x00\n00105$:\n'
            expected = source.replace('ld e,c\n', '').replace('ld a,#0x00\n', '')
            self.assertEqual(fold_local_reloads(source), expected)
            self.assertEqual(fold_local_reloads(expected), expected)
        self.check_gaps(fold_local_reloads, self.guard, ('inc c', 'dec e', 'pop de'))
        for old, new in [('ld c,e', 'ld c,d'), ('ld e,c', 'ld e,b'),
                         ('jp c', 'jp nc'), ('sbc a,c', 'sbc a,e')]:
            source = self.guard.replace(old, new)
            self.assertEqual(fold_local_reloads(source), source)

    def test_boolean_stack_spill(self):
        for offset in (1, 7, 127):
            source = self.spill.replace('7(sp)', f'{offset}(sp)')
            expected = source.replace('xor a,a\nor a,(hl)', '\tor\ta,a')
            self.assertEqual(fold_zero_test_reloads(source), expected)
            self.assertEqual(fold_zero_test_reloads(expected), expected)
        self.check_gaps(fold_zero_test_reloads, self.spill,
                        ('inc hl', 'pop hl', 'inc a', 'ld (hl),b', 'push bc'))
        for old, new in [('7(sp)', '0(sp)'), ('7(sp)', '128(sp)'),
                         ('lda hl,7(sp)', 'ld hl,#_global'), ('rla', 'rl h'),
                         ('dec hl', 'inc hl'), ('ld (hl),a', 'ld (hl),c')]:
            source = self.spill.replace(old, new)
            self.assertEqual(fold_zero_test_reloads(source), source)

    def test_dead_shift_count_copy(self):
        for reg in 'bc':
            body = f'inc a\nld {reg},#0x01\n'
            source = f'ld {reg},a\n' + body
            self.assertEqual(fold_local_reloads(source), body)
            raw = f'ld {reg},a\nld a,{reg}\n' + body
            self.assertEqual(fold_local_reloads(raw), body)
            self.check_gaps(fold_local_reloads, source,
                            ('push bc', f'add a,{reg}', f'ld (hl),{reg}', 'inc bc'))
            live = source.replace(f'ld {reg},#0x01', 'rl b')
            self.assertEqual(fold_local_reloads(live), live)


class LocalReloadTests(unittest.TestCase):
    def test_copies_and_stack(self):
        for prefix, reload in [('ld c,e', 'ld e,c'), ('ld c,e\nadd sp,4', 'ld e,c'),
                               ('ld c,a\nlda sp,4(sp)', 'ld a,c'),
                               ('ld a,e\nld (hl),e', 'ld a,e'),
                               ('lda hl,2(sp)\nld (hl),a', 'ld a,(hl)'),
                               ('lda hl,2(sp)\nld (hl),e\nlda hl,2(sp)', 'ld e,(hl)')]:
            self.assertEqual(fold_local_reloads(prefix + '\n' + reload), prefix + '\n')

    def test_unknown_memory_and_registers(self):
        for source in ('ld (hl),e\nld a,e', 'ld (hl),a\nld a,(hl)',
                       'ld c,e\nld e,b\nld e,c', 'ld a,c\nld c,b\nld a,c'):
            self.assertEqual(fold_local_reloads(source), source)

    def test_barriers(self):
        for op in ('001$:', 'call _f', 'jp z,001$', 'jr 001$', '.db 0', 'inc e',
                   'inc hl', 'lda hl,3(sp)', 'ld (hl),b', 'pop bc', 'add sp,4'):
            source = f'lda hl,2(sp)\nld (hl),e\n{op}\nld e,(hl)'
            self.assertEqual(fold_local_reloads(source), source)

    def test_surviving_spill(self):
        prefix = 'lda hl,4(sp)\nld (hl),e\nlda sp,2(sp)\n'
        self.assertEqual(fold_local_reloads(prefix + 'ld a,(hl)'), prefix + '\tld\ta,e\n')
        for barrier in ('ld e,c', 'ld (de),a', 'call _f', 'lda sp,3(sp)', 'inc hl'):
            source = prefix + barrier + '\nld a,(hl)'
            self.assertEqual(fold_local_reloads(source), source)

    def test_stack_zero_test(self):
        for setup in ('lda hl,3(sp)', 'lda hl,127(sp)', 'lda hl,1(sp)\ndec hl'):
            prefix = setup + '\nld (hl),a\n'
            source = prefix + 'xor a,a\n; test\nor a,(hl)\n'
            self.assertEqual(fold_zero_test_reloads(source), prefix + '; test\n\tor\ta,a\n')

    def test_stack_zero_requires_known_byte(self):
        source = 'lda hl,3(sp)\nld (hl),a\nxor a,a\nor a,(hl)\n'
        for old, new in [('3(sp)', '128(sp)'), ('3(sp)', '-1(sp)'),
                         ('lda hl,3(sp)', 'ld hl,#_global'), ('(hl),a', '(hl),b'),
                         ('xor a,a', 'xor a,c'), ('or a,(hl)', 'or a,c')]:
            changed = source.replace(old, new)
            self.assertEqual(fold_zero_test_reloads(changed), changed)

        for setup in ('dec hl', 'lda hl,0(sp)\ndec hl', 'lda hl,128(sp)\ndec hl',
                      'lda hl,1(sp)\ninc hl', 'lda hl,2(sp)\n001$:\ndec hl'):
            changed = source.replace('lda hl,3(sp)', setup)
            self.assertEqual(fold_zero_test_reloads(changed), changed)

    def test_saved_mask_zero_test(self):
        for reg in 'bcde':
            prefix = f'and a,#0xAf\nld {reg},a\n; keep\n'
            expected = prefix + f'\tor\ta,{reg}\n'
            self.assertEqual(fold_zero_test_reloads(prefix + 'or a,a\n'), expected)
            self.assertEqual(fold_zero_test_reloads(expected), expected)
        ops = ['and a,#0x0F', 'ld b,a', 'or a,a']
        for gap in (1, 2):
            for op in ('001$:', 'call _f', 'jp z,001$', 'jr 001$', 'ret', '.db 0',
                       'inc a', 'inc b', 'pop bc', 'ld a,(hl)', 'ld (hl),b'):
                source = '\n'.join(ops[:gap] + [op] + ops[gap:])
                self.assertEqual(fold_zero_test_reloads(source), source)
        for old, new in [('b,a', 'b,c'), ('b,a', '(hl),a'), ('or a,a', 'or a,c'),
                         ('or a,a', 'and a,a'), ('#0x0F', '#_symbol')]:
            source = '\n'.join(ops).replace(old, new)
            self.assertEqual(fold_zero_test_reloads(source), source)

    def test_return_byte_test(self):
        prefix = 'lda hl,4(sp)\nld (hl),e\nadd sp,4\n'
        source = fold_local_reloads(prefix + 'ld a,(hl)\nor a,a\n')
        expected = prefix + '\tld\ta,e\n\tor\ta,e\n'
        self.assertEqual(fold_zero_test_reloads(source), expected)
        self.assertEqual(fold_zero_test_reloads(expected), expected)
        for changed in ('ld a,c\nor a,a', 'ld a,e\nor a,b', 'ld a,e\nand a,a'):
            self.assertEqual(fold_zero_test_reloads(changed), changed)

    def test_zero_test_barriers(self):
        stack = 'lda hl,3(sp)\nld (hl),a\n'
        for before, after in [('lda hl,3(sp)\n', 'ld (hl),a\nxor a,a\nor a,(hl)'),
                              (stack, 'xor a,a\nor a,(hl)'),
                              (stack + 'xor a,a\n', 'or a,(hl)'),
                              ('ld a,e\n', 'or a,a')]:
            for op in ('001$:', 'call _f', 'jp z,001$', 'jr 001$', '.db 0',
                       'inc a', 'inc e', 'inc hl', 'ld (hl),b', 'pop af'):
                source = before + op + '\n' + after
                self.assertEqual(fold_zero_test_reloads(source), source)

    def test_dead_mask_input(self):
        source = 'ld c,(hl)\nld a,c\nand a,#0x0F\nld c,a'
        self.assertEqual(fold_local_reloads(source), '\tld\ta,(hl)\nand a,#0x0F\nld c,a')
        for change in ('ld b,a', 'entry:\nld c,a', 'call _f\nld c,a'):
            changed = source.replace('ld c,a', change)
            self.assertEqual(fold_local_reloads(changed), changed)

    def test_low_byte_of_stack_word(self):
        prefix = 'lda hl,1(sp)\nld (hl),a\ndec hl\nld (hl),e\n'
        self.assertEqual(fold_local_reloads(prefix + 'ld b,(hl)'), prefix + '\tld\tb,e\n')
        for offset in ('0', '128'):
            source = prefix.replace('1(sp)', offset + '(sp)') + 'ld b,(hl)'
            self.assertEqual(fold_local_reloads(source), source)

    def test_dead_copy_before_immediate_or(self):
        source = 'ld c,a\nor a,#0x09\nld c,a'
        self.assertEqual(fold_local_reloads(source), 'or a,#0x09\nld c,a')
        for operation in ('or a,c', 'call _f', 'jp z,001$', '001$:', 'or a,#1\ninc c'):
            changed = source.replace('or a,#0x09', operation)
            self.assertEqual(fold_local_reloads(changed), changed)

    def test_unused_widening_copy(self):
        body = 'ld a,c\nand a,#0x80\nlda hl,1(sp)\nld (hl+),a\nld b,#0x00'
        self.assertEqual(fold_local_reloads('ld b,a\n' + body), body)
        for op in ('ld d,b', 'push bc', 'ld (hl),b', 'jp z,001$', '001$:',
                   'call _f', '.db 0', 'add a,b', 'ld b,(bc)'):
            source = 'ld b,a\n' + op + '\n' + body
            self.assertEqual(fold_local_reloads(source), source)

    def test_literal_survives_pointer_arithmetic(self):
        prefix = 'ld b,#0x00\nadd hl,bc\nld d,h\nld (hl+),a\nld a,(hl)\nadd a,a\nld c,a\n'
        self.assertEqual(fold_local_reloads(prefix + 'ld b,#0x00'), prefix)
        for op in ('ld b,a', 'pop bc', 'ld b,#0x01', 'ld bc,#0', 'inc b', 'call _f',
                   '.db 0', 'jp z,001$', '001$:', 'ld b,(hl)', 'rl b'):
            source = prefix + op + '\nadd hl,bc\nld b,#0x00'
            self.assertEqual(fold_local_reloads(source), source)


class LocalAccumulatorTests(unittest.TestCase):
    def test_zero_after_xor(self):
        for zero in ('#0', '#0x00'):
            prefix = 'xor a,a\n; negate\n'
            source = prefix + f'ld a,{zero}\nsbc a,c'
            self.assertEqual(fold_local_reloads(source), prefix + 'sbc a,c')
        for op in ('xor a,c', 'or a,a', 'xor a,a\ninc a', 'xor a,a\n001$:',
                   'xor a,a\ncall _f', 'xor a,a\njp z,001$', 'xor a,a\n.db 0'):
            source = op + '\nld a,#0x00\nsbc a,c'
            self.assertEqual(fold_local_reloads(source), source)
        for load in ('ld b,#0', 'ld a,#0x01', 'ld a,#0+1', 'ld a,(hl)'):
            source = 'xor a,a\n' + load + '\nsbc a,c'
            self.assertEqual(fold_local_reloads(source), source)

    def test_pointer_setup(self):
        for prefix, reload, use in (
                ('ld c,a\nld hl,#_value + 0\nld b,(hl)', 'ld a,c', 'push af'),
                ('ld a,b\nld (de),a\nlda hl,1(sp)\nld e,(hl+)\nld d,(hl)',
                 'ld a,b', 'ld (de),a')):
            source = f'{prefix}\n; reload\n{reload}\n{use}'
            self.assertEqual(fold_local_reloads(source), f'{prefix}\n; reload\n{use}')

    def test_pointer_setup_barriers(self):
        for step in ('001$:', 'call _f', 'jp z,001$', 'jr 001$', '.db 0',
                     'ld a,(hl)', 'ld c,(hl+)', 'inc c', 'pop bc', 'pop af',
                     'ld bc,#0', 'xor a,a', 'ld c,d', 'ld a,e', 'ret'):
            source = f'ld c,a\nld b,(hl)\n{step}\nld a,c\npush af'
            self.assertEqual(fold_local_reloads(source), source, step)

    def test_repeated_argument_byte(self):
        middle = 'ldh (_port+0),a\nld hl,#_text + 0\npush hl\n'
        for value in ('0x00', '0x01', '0xFF'):
            load = f'ld a,#{value}\n'
            source = load + middle + load + 'push af'
            self.assertEqual(fold_local_reloads(source), load + middle + 'push af')
        for load in ('ld a,#0x02', 'ld a,#0x01+1', 'ld b,#0x01'):
            source = 'ld a,#0x01\n' + middle + load
            self.assertEqual(fold_local_reloads(source), source)
        for change in ('ldh a,(_port+0)', 'ldh (_port+0),b'):
            source = 'ld a,#0x01\n' + middle.replace('ldh (_port+0),a', change) + 'ld a,#0x01'
            self.assertEqual(fold_local_reloads(source), source)

    def test_argument_barriers_at_every_boundary(self):
        instructions = ['ld a,#0x01', 'ldh (_port+0),a', 'ld hl,#_text + 0',
                        'push hl', 'ld a,#0x01']
        for at in range(1, len(instructions)):
            for op in ('001$:', '_entry:', 'call _f', 'jp z,001$', 'jr 001$', 'ret',
                       '.db 0', 'inc a', 'pop af', 'ld a,(hl)', 'xor a,a'):
                source = '\n'.join(instructions[:at] + [op] + instructions[at:])
                self.assertEqual(fold_local_reloads(source), source, source)


class LocalWindowTests(unittest.TestCase):
    def check_barriers(self, ops):
        for at in range(1, len(ops)):
            for step in ('001$:', '_entry:', '.db 0', 'call _f', 'ret', 'jp z,001$',
                         'jr 001$', 'inc a', 'pop bc', 'ld (hl),b', 'inc de'):
                source = '\n'.join(ops[:at] + [step] + ops[at:])
                self.assertEqual(fold_local_reloads(source), source, source)

    def test_de_store(self):
        for value in ('_buffer + 0', '_table', '0xCAFE'):
            load = 'ld de,#' + value
            ops = [load, 'ld (de),a', load]
            self.assertEqual(fold_local_reloads('\n'.join(ops)), load + '\nld (de),a\n')
        self.check_barriers(ops)
        for first, last in [(load, 'ld de,#0xCAFF'), ('ld de,#.', 'ld de,#.'),
                            ('ld de,#_x + .', 'ld de,#_x + .')]:
            source = first + '\nld (de),a\n' + last
            self.assertEqual(fold_local_reloads(source), source)

    def test_indirect_transfer_keeps_copy_after_pointer_recovery(self):
        recovery = 'dec hl\nld e,(hl)\ninc hl\nld d,(hl)\n'
        for reg in 'bc':
            save = f'ld {reg},a\n; pointer\n'
            reload = f'ld a,{reg}\n'
            store = 'ld (de),a\n'
            prefix = 'ld a,(de)\n' + save + recovery
            source = prefix + reload + store
            self.assertEqual(fold_local_reloads(source), source)
            # Arithmetic results and argument pushes still use A directly.
            for op in ('add a,(hl)', 'add a,#0xFF'):
                body = op + '\n' + save + recovery
                self.assertEqual(fold_local_reloads(body + reload + store), body + store)
                for gap in ('001$:', 'call _f', 'jp z,001$', 'jr 001$', 'pop bc',
                            'ld a,(de)', f'inc {reg}', 'xor a,a', '.db 0'):
                    source = body + gap + '\n' + reload + store
                    self.assertEqual(fold_local_reloads(source), source, gap)
            self.assertEqual(fold_local_reloads(prefix + reload + 'push af'), prefix + 'push af')

    def test_descending_pointer(self):
        ops = ['ld c,a', 'dec hl', 'dec hl', 'ld e,(hl)', 'inc hl', 'ld d,(hl)',
               'ld a,c', 'ld (de),a']
        self.assertEqual(fold_local_reloads('\n'.join(ops)), '\n'.join(ops[:-2] + ops[-1:]))
        self.check_barriers(ops)


class TransferReloadTests(unittest.TestCase):
    def test_de_store_with_byte_setup(self):
        for base in ('ld de,#_array + 0', 'ld de,#0x1234'):
            for value in ('b', 'c', 'e', '#0x7F'):
                ops = [base, 'ld a,' + value, 'ld (de),a', base]
                prefix = '\n'.join(ops[:-1]) + '\n'
                self.assertEqual(fold_transfer_reloads(prefix + base), prefix)
                for gap in range(1, len(ops)):
                    for op in ('call _f', '001$:', 'jp z,001$', 'jr 001$', '.db 0', 'inc de'):
                        source = '\n'.join(ops[:gap] + [op] + ops[gap:])
                        self.assertEqual(fold_transfer_reloads(source), source)
                for changed in ('ld de,#_other', 'ld de,#0x1235'):
                    self.assertEqual(fold_transfer_reloads(prefix + changed), prefix + changed)
        for op in ('ld e,c', 'ld d,#0x00', 'ld a,(hl+)', 'pop de', 'dec de'):
            source = f'{base}\n{op}\nld (de),a\n{base}'
            self.assertEqual(fold_transfer_reloads(source), source)
        short = 'ld a,c\nld (de),a\n' + base
        self.assertEqual(fold_transfer_reloads(short), short)

    def test_saved_register_across_byte_transfer(self):
        transfer = ['lda hl,0(sp)', 'ld a,(hl)', 'ldh (_port+0),a',
                    'ld hl,#_destination + 0', 'ld (hl),a']
        for reg in 'bc':
            ops = [f'ld {reg},e', *transfer, f'ld e,{reg}']
            prefix = '\n'.join(ops[:-1]) + '\n'
            self.assertEqual(fold_transfer_reloads(prefix + ops[-1]), prefix)
            for op in (f'inc {reg}', f'ld {reg},#0x01', 'ld e,a', 'pop de',
                       'call _f', 'jp z,001$', '001$:', 'jr 001$', '.db 0', 'ret'):
                for gap in range(1, len(ops)):
                    source = '\n'.join(ops[:gap] + [op] + ops[gap:])
                    self.assertEqual(fold_transfer_reloads(source), source, source)
        for op in ('ldh (_port+0),a', 'ld hl,#_destination + 0'):
            source = f'lda hl,1(sp)\nld (hl),e\n{op}\nld a,(hl)'
            self.assertEqual(fold_transfer_reloads(source), source)
        source = 'ld a,e\nld a,(hl)\nld e,a'
        self.assertEqual(fold_transfer_reloads(source), source)

    def test_reverse_word_copies_keep_both_saved_bytes(self):
        for pair in ('bc', 'cb', 'de', 'ed'):
            for hl in ('hl', 'lh'):
                saves = [f'ld {dst},{src}\n' for dst, src in zip(pair, hl)]
                back = [f'ld {src},{dst}\n' for dst, src in zip(pair, hl)]
                for order in (back, back[::-1]):
                    source = ''.join(saves + ['; saved\n'] + order) + 'push hl\n'
                    expected = ''.join(saves) + '; saved\npush hl\n'
                    self.assertEqual(fold_transfer_reloads(source), expected)
                    self.assertEqual(fold_transfer_reloads(expected), expected)

    def test_reverse_hl_copies_stop_on_clobber_or_control_flow(self):
        for gap in ('ld b,c', 'ld l,h', 'ld b,h', 'ld l,(hl)', 'ld a,(hl+)',
                    'ld hl,#_dest + 0', 'lda hl,0(sp)', 'inc hl', 'pop bc', 'pop hl',
                    'call _f', '001$:', '_entry:', 'jp nz,001$', 'jr 1$', 'ret', '.db 1'):
            source = f'ld b,l\nld c,h\n{gap}\nld l,b\npush hl\n'
            self.assertEqual(fold_transfer_reloads(source), source)
        source = 'ld b,l\nld c,h\nld l,c\nld h,b\npush hl\n'
        self.assertEqual(fold_transfer_reloads(source), source)

    def test_reverse_copy_after_argument_cleanup(self):
        for cleanup in ('lda sp,1(sp)', 'lda sp,2(sp)', 'add sp,3', 'add sp,#4'):
            ops = ['ld b,e', cleanup, 'lda hl,0(sp)', 'ld a,(hl)', 'ldh (_port+0),a',
                   'ld hl,#_dest + 0', 'ld (hl),a', 'ld e,b']
            prefix = '\n'.join(ops[:-1]) + '\n'
            self.assertEqual(fold_transfer_reloads(prefix + 'ld e,b\nret'), prefix + 'ret')
            # Leave room for the barrier inside the lookahead limit.
            short = [ops[0], cleanup, 'ld (hl),a', ops[-1]]
            for gap in range(1, len(short)):
                for barrier in ('ld b,c', 'inc e', 'pop bc', 'pop de', 'call _f', 'jp nz,1$',
                                'jr 1$', '1$:', '_entry:', 'ret', '.db 0', 'add sp,#.'):
                    source = '\n'.join(short[:gap] + [barrier] + short[gap:])
                    self.assertEqual(fold_transfer_reloads(source), source)

    def test_spill_across_split_arguments(self):
        for cleanup in ('lda sp,2(sp)', 'add sp,2'):
            for order in ('bc', 'cb'):
                setup = [f'ld {reg},#0x0F' for reg in order]
                ops = ['lda hl,2(sp)', 'ld (hl),e', cleanup, *setup, 'ld a,(hl)']
                prefix = '\n'.join(ops[:-1]) + '\n'
                expected = prefix + '\tld\ta,e\n'
                self.assertEqual(fold_transfer_reloads(prefix + ops[-1]), expected)
                self.assertEqual(fold_transfer_reloads(expected), expected)
                for op in ('inc hl', 'inc e', 'add sp,1', 'ld (de),a', 'ld e,#0x00',
                           'call _f', 'jp 001$', '001$:', 'jr z,001$', '.db 0', 'pop bc'):
                    source = '\n'.join(ops[:-2] + [op] + ops[-2:])
                    self.assertEqual(fold_transfer_reloads(source), source, source)
                for reg in order:
                    source = f'ld {reg},e\n' + '\n'.join(setup) + f'\nld e,{reg}'
                    self.assertEqual(fold_transfer_reloads(source), source)


    def test_spill_bounds_and_relocations(self):
        for low, high in ('bc', 'cb'):
            prefix = ('lda hl,1(sp)\nld (hl),e\nlda sp,1(sp)\n'
                      f'ld {low},#<_table\nld {high},#>_table\n')
            source = prefix + 'ld a,(hl)\n'
            self.assertEqual(fold_transfer_reloads(source), prefix + '\tld\ta,e\n')
            for old, new in [('hl,1', 'hl,0'), ('hl,1', 'hl,128'), ('hl,1', 'hl,-1'),
                             ('sp,1', 'sp,2'), ('sp,1', 'sp,-1'), ('(hl),e', '(hl),d'),
                             ('#<_table', '(hl+)'), ('#>_table', '#>.'),
                             (f'ld {high},', 'ld e,'), ('a,(hl)', 'a,(hl+)')]:
                changed = source.replace(old, new)
                self.assertEqual(fold_transfer_reloads(changed), changed)


class StackHramTests(unittest.TestCase):
    prefix = 'lda hl,5(sp)\nld a,(hl) ; argument\nldh (_shadow+0),a\n'
    source = prefix + 'ld a,(hl)\n'

    def test_preserves_read_and_store(self):
        for slot in ('0', '5', '127'):
            for name, address in (('shadow', 0xff80), ('_shadow', 0xfffe)):
                source = self.source.replace('5(sp)', slot + '(sp)')
                expected = self.prefix.replace('5(sp)', slot + '(sp)')
                self.assertEqual(fold_stack_hram_reloads(source * 2, {name: address}),
                                 expected * 2)

    def test_io_unknown_and_aliases(self):
        for symbols in ({}, {'shadow': 0xff7f}, {'shadow': 0xffff}, {'shadow': 0x80},
                        {'shadow': 0xff80, '_shadow': 0xff46}, {'other': 0xff80}):
            self.assertEqual(fold_stack_hram_reloads(self.source, symbols), self.source)

    def test_local_definition_is_not_an_external_symbol(self):
        for definition in ('_shadow = 0xff46', '_shadow::'):
            source = definition + '\n' + self.source
            self.assertEqual(fold_stack_hram_reloads(source, {'shadow': 0xff80}), source)

    def test_exact_stack_proof(self):
        for old, new in [('5(sp)', x) for x in ('-1(sp)', '128(sp)', '05(sp)')] + [
                ('lda hl,5(sp)', 'ld hl,#_buffer'), ('(hl)', '(hl+)'),
                ('+0', '+1'), ('ldh (_shadow+0),a', 'ldh a,(_shadow+0)')]:
            source = self.source.replace(old, new, 1)
            self.assertEqual(fold_stack_hram_reloads(source, {'shadow': 0xff80}), source)

    def test_every_gap(self):
        ops = self.source.splitlines(True)
        for gap in range(1, len(ops)):
            for barrier in ('00101$:', 'call _f', 'jp nz,00101$', 'inc a', 'dec hl',
                            'ld (hl),c', 'pop af', 'push bc', '.db 0', 'ret'):
                source = ''.join(ops[:gap] + [barrier + '\n'] + ops[gap:])
                self.assertEqual(fold_stack_hram_reloads(source, {'shadow': 0xff80}), source)


class DeadByteTests(unittest.TestCase):
    word = ('lda hl,0(sp)\nld (hl+),a\nld (hl),#0x00\ndec hl\n'
            'ld a,(hl)\nand a,#0xDF\nld b,a\n')
    fetch = 'inc hl\nld c,(hl)\n'
    reset = 'lda hl,6(sp)\nld (hl),b\ndec hl\ndec hl\n'

    def test_narrowed_stack_word(self):
        for offset in (0, 126):
            for pair in ('bc', 'de'):
                def rename(text):
                    return re.sub(r'\b[bc]\b', lambda m: pair['bc'.index(m[0])], text)
                prefix = rename(self.word.replace('0(sp)', f'{offset}(sp)'))
                tail = rename('; keep\n' + self.reset + 'ld c,(hl)\n')
                source = prefix + rename(self.fetch) + tail
                self.assertEqual(fold_dead_byte_reloads(source), prefix + tail)
                self.assertEqual(fold_dead_byte_reloads(prefix + tail), prefix + tail)

    def test_narrowing_requires_private_word_and_both_kills(self):
        source = self.word + self.fetch + self.reset + 'ld c,(hl)\n'
        for setup in ('ld hl,#_port', 'lda hl,-1(sp)', 'lda hl,127(sp)', 'lda hl,01(sp)'):
            other = source.replace('lda hl,0(sp)', setup)
            self.assertEqual(fold_dead_byte_reloads(other), other)
        for gap in ('00101$:', 'call _fn', 'jp z,00101$', 'jr 00101$', 'ret',
                    '.db 1', 'push bc', 'inc c', 'ld (hl),c', 'ld a,(bc)', 'ld h,a'):
            for before in ('dec hl\nld a,(hl)', 'lda hl,6(sp)', 'dec hl\ndec hl'):
                other = source.replace(before, gap + '\n' + before)
                self.assertEqual(fold_dead_byte_reloads(other), other, gap)
        for tail in ('', 'ld d,(hl)\n', 'ld c,b\n', 'add hl,bc\nld c,(hl)\n'):
            other = self.word + self.fetch + self.reset + tail
            self.assertEqual(fold_dead_byte_reloads(other), other)

    load = 'ld c,(hl)\nld a,c ; 2\n'
    branch = 'cp a,#0x01\njp z,00101$\n'
    exits = 'ld c,a\nret\n00101$:\npop bc\nret\n'

    def test_direct_mask_input(self):
        for temp, other in (('c', 'b'), ('b', 'c')):
            for operand in (other, '(hl)'):
                load = f'ld {temp},{operand}\n; keep\nld a,{temp}\n'
                tail = f'and a,#0x0F\nld {temp},a\nld (de),a\n'
                expected = f'\tld\ta,{operand}\n; keep\n' + tail
                self.assertEqual(fold_dead_byte_reloads(load + tail), expected)
                self.assertEqual(fold_dead_byte_reloads(expected), expected)
                for gap in ('001$:', 'call _f', 'jp 001$', 'jr z,001$', 'inc hl',
                            f'ld {temp},a', f'inc {other}', 'pop bc', '.db 0'):
                    source = load.replace('; keep', gap) + tail
                    self.assertEqual(fold_dead_byte_reloads(source), source, gap)
                for use in (f'and a,{temp}', f'ld {other},{temp}', 'push bc',
                            'call _f', 'ldh (c),a', 'ret', 'unknown'):
                    source = load + use + '\n' + tail
                    self.assertEqual(fold_dead_byte_reloads(source), source, use)
                for tail in ('', 'and a,#0xFF\n', f'and a,#0x00\nld {other},a'):
                    self.assertEqual(fold_dead_byte_reloads(load + tail), load + tail)

    def test_mask_then_branch_over_jump_requires_both_kills(self):
        load = 'ld b,(hl)\nld a,b\n'
        body = ('and a,#0x0F\njr nz,001$\njp 002$\n001$:\nld b,#0xF0\n'
                'jp 003$\n002$:\nld b,#0x0F\n003$:\nld a,b\n')
        self.assertEqual(fold_dead_byte_reloads(load + body), '\tld\ta,(hl)\n' + body)
        for kill in ('ld b,#0xF0', 'ld b,#0x0F'):
            for use in ('ld a,b', 'push bc', 'ld (hl),b', 'ret', 'call _f', 'jp (hl)'):
                source = load + body.replace(kill, use + '\n' + kill)
                self.assertEqual(fold_dead_byte_reloads(source), source, use)
        for old, new in (('001$:', '004$:'), ('002$:', 'other:'),
                         ('jp 002$', 'jp 003$'), ('jp 002$', 'jp nz,002$'),
                         ('jp 002$', 'jp 099$'), ('001$:', '001$:\n1$:'),
                         ('002$:', '002$:\n002$:'), ('jr nz,001$', 'jr nz,003$')):
            source = load + body.replace(old, new)
            self.assertEqual(fold_dead_byte_reloads(source), source, new)

    def test_all_switch_exits_overwrite(self):
        chain = (self.branch + '00110$:\ncp a,#0x03\njp nc,00101$\n'
                 'bit 3,a\njp nz,00102$\njp 00103$\n'
                 '00101$:\nld hl,#_flag + 0\nld (hl),#0x00\njp 00103$\n'
                 '00102$:\nld bc,#0x0000\nret\n00103$:\npop bc\nret\n')
        for reg in 'bc':
            source = self.load.replace('c', reg) + chain
            expected = '\tld\ta,(hl)\n' + chain
            self.assertEqual(fold_dead_byte_reloads(source), expected)
            self.assertEqual(fold_dead_byte_reloads(expected), expected)

    def test_either_live_successor_blocks(self):
        for op in ('ld a,c', 'ld b,c', 'push bc', 'inc bc', 'ld a,(bc)', 'bit 0,c',
                   'ldh (c),a', 'ld c,c', 'call _f', 'ret', 'jp (hl)', '.db 0', '_entry:'):
            for kill in ('ld c,a', 'pop bc'):
                source = self.load + self.branch + self.exits.replace(kill, op + '\n' + kill)
                self.assertEqual(fold_dead_byte_reloads(source), source)

    def test_ambiguous_or_missing_control_flow(self):
        for edge in ('jr z,00101$', 'jp z,00200$', 'jp z,_exit', 'jp z,00101$\n00101$:',
                     'jp z,00101$\n101$:', 'jp z,00101$\n.area _CODE',
                     '00102$:\njp nz,00102$', 'jp 00101$\n_other:'):
            source = self.load + edge + '\n' + self.exits
            self.assertEqual(fold_dead_byte_reloads(source), source)

    def test_no_entry_or_mutation_between_loads(self):
        for gap in ('00101$:', 'inc hl', 'ld c,b', 'call _f', 'jp 00101$', 'push af'):
            source = 'ld c,(hl)\n' + gap + '\nld a,c\npop bc'
            self.assertEqual(fold_dead_byte_reloads(source), source)



class StagedIndexTests(unittest.TestCase):
    HEAD = 'lda hl,2(sp)\nld a,(hl)\ncp #0x10\njp nc,00108$\n'
    TAIL = 'ld hl,#0xAFF0\nadd hl,de\npush hl\ncall _f\nld c,e\n00108$:\nret\n'

    def test_dead_stage_feeds_index_from_a(self):
        source = self.HEAD + 'ld c,(hl)\nld e,c\nld d,#0x00\n' + self.TAIL
        self.assertEqual(fold_conditional_a_reloads(source),
                         self.HEAD + '\tld\te,a\nld d,#0x00\n' + self.TAIL)

    def test_live_or_unproven_stage_stays(self):
        for tail in (self.TAIL.replace('push hl', 'ld a,c'),
                     self.TAIL.replace('push hl', 'push bc'),
                     self.TAIL.replace('push hl', '00109$:'),
                     self.TAIL.replace('push hl', 'jp z,00108$'),
                     self.TAIL.replace('call _f', 'rst 0x08'),
                     self.TAIL.replace('ld c,e\n', '')):
            source = self.HEAD + 'ld c,(hl)\nld e,c\nld d,#0x00\n' + tail
            self.assertEqual(fold_conditional_a_reloads(source), source)


class ZeroAddressTests(unittest.TestCase):
    def test_carry_producing_setup_stays(self):
        for setup in ('lda hl,3(sp)', 'ld e,c\nld d,b\nld hl,#_array + 0\nadd hl,de'):
            prefix = 'xor a,a\n' + setup + '\n'
            self.assertEqual(fold_local_reloads(prefix + 'ld a,#0x00\nsbc a,(hl)'),
                             prefix + 'sbc a,(hl)')

    def test_indexed_stores_reuse_zero(self):
        setup = ('ld (de),a\nld de,#_table + 0\nlda hl,4(sp)\nld l,(hl)\n'
                 'ld h,#0x00\nadd hl,de\nld e,l\nld d,h\n')
        source = 'ld a,#0x00\n' + setup + 'ld a,#0x00\nld (de),a'
        expected = 'ld a,#0x00\n' + setup + 'ld (de),a'
        self.assertEqual(fold_local_reloads(source), expected)
        for change in ('ld a,(hl)', 'ld a,(de)', 'ld a,#0x01'):
            clobbered = source.replace('ld l,(hl)', change)
            self.assertEqual(fold_local_reloads(clobbered), clobbered)

    def test_zero_proof_barriers(self):
        for op in ('inc a', 'pop af', 'add a,c', 'ld a,(hl)', 'call _f', '00101$:',
                   'jp z,00101$', 'jr 00101$', 'ret', '.db 0'):
            source = 'xor a,a\nlda hl,3(sp)\n' + op + '\nadd hl,de\nld a,#0\nsbc a,(hl)'
            self.assertEqual(fold_local_reloads(source), source)
