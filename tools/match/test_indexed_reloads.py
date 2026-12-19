"""Proof boundaries for SDCC indexed pointer spills and stores."""
import unittest

from a_reloads import fold_indexed_hram_reloads, fold_indexed_stack_reloads


class IndexedReloads(unittest.TestCase):
    read = 'ldh a,(_index+0)\n'
    spill = (read + 'ld c,a\nld de,#_array + 0\nld l,c\nld h,#0x00\nadd hl,de\n'
             'ld a,l\nld d,h\nlda hl,126(sp)\nld (hl+),a\nld (hl),d\n')
    kill = 'ld a,#<_next\n'
    hram = spill + read + 'ld c,a\n' + kill
    store = ('ld de,#_array + 0\nlda hl,0(sp)\nld l,(hl)\nld h,#0x00\n'
             'add hl,de\nld e,l\nld d,h\nlda hl,127(sp)\nld a,(hl)\nld (de),a\n')
    stack = store + 'ld a,(hl)\n'
    split = ('lda hl,5(sp)\nld b,(hl)\nld a,#<_array\nadd a,b\nld e,a\n'
             'ld a,#>_array\nadc a,#0x00\nld d,a\ndec hl\ndec hl\n'
             'ld a,(hl)\nld (de),a\nld a,(hl)\n')

    guard = (read + 'ld b,a\nld a,#<_table\nadd a,b\nld e,a\nld a,#>_table\n'
             'adc a,#0x00\nld d,a\nld a,(de)\nlda hl,127(sp)\nld (hl),a\n'
             'xor a,a\nor a,(hl)\njp z,001$\n')

    def test_saved_index_survives_zero_guard_and_pointer_spill(self):
        for src, dst in ('cb', 'bc'):
            guard = self.guard.replace('ld b,a', f'ld {dst},a').replace('add a,b', f'add a,{dst}')
            spill = self.spill.replace('ld c,a', f'ld {src},a').replace('ld l,c', f'ld l,{src}')
            for jump in ('jp z,001$', 'jp nz, 002$'):
                prefix = guard.replace('jp z,001$', jump) + '; fallthrough\n' + spill
                source = prefix + self.read + f'ld {dst},a\n' + self.kill
                for symbols in ({'index': 0xff80}, {'_index': 0xfffe}):
                    expected = prefix + self.kill
                    self.assertEqual(fold_indexed_hram_reloads(source, symbols), expected)
                    self.assertEqual(fold_indexed_hram_reloads(expected, symbols), expected)

    def test_guard_failure_preserves_required_register_copy(self):
        tail = self.spill + self.read + 'ld b,a\n' + self.kill
        fallback = self.spill + '\tld\tb,c\n' + self.kill
        symbols = {'index': 0xff80, 'other': 0xff81}
        ops = self.guard.splitlines(True)
        for i in range(1, len(ops) + 1):
            for gap in ('001$:', '_entry::', '.db 0', 'call _f', 'ret', 'jp 002$',
                        'jr nz,002$', 'inc b', 'pop bc', 'inc sp', 'ld (de),a',
                        'ldh (_index+0),a', 'ld h,c', 'unknown'):
                prefix = ''.join(ops[:i] + [gap + '\n'] + ops[i:])
                self.assertEqual(fold_indexed_hram_reloads(prefix + tail, symbols),
                                 prefix + fallback, prefix)
        for old, new in (('_index', '_other'), ('ld b,a', 'ld c,a'), ('127(sp)', '128(sp)'),
                         ('127(sp)', '-1(sp)'), ('jp z,001$', 'jp 001$')):
            prefix = self.guard.replace(old, new)
            self.assertEqual(fold_indexed_hram_reloads(prefix + tail, symbols), prefix + fallback)
        source = self.guard + tail
        for bad in ({}, {'_index': 0xff80, 'index': 0xff81}, {'index': 0xff7f}):
            self.assertEqual(fold_indexed_hram_reloads(source, bad), source)

    def test_hram_preserves_destination_and_both_spill_bytes(self):
        for src in 'bc':
            prefix = self.spill.replace('ld c,a', f'ld {src},a').replace('ld l,c', f'ld l,{src}')
            for dst in 'bc':
                copy = '' if src == dst else f'\tld\t{dst},{src}\n'
                before = prefix + self.read + '; copy\n' + f'ld {dst},a\n' + self.kill
                after = prefix + '; copy\n' + copy + self.kill
                for symbols in ({'_index': 0xff80}, {'index': 0xfffe}):
                    self.assertEqual(fold_indexed_hram_reloads(before * 2, symbols), after * 2)
                    self.assertEqual(fold_indexed_hram_reloads(after, symbols), after)

    def test_stack_retains_store_even_for_possible_alias(self):
        for symbols in ({'array': 0xc000}, {'_array': 0xcf00}):
            tail = '; reload\ncp #0x10\n'
            before = self.stack + tail
            after = self.store + tail
            self.assertEqual(fold_indexed_stack_reloads(before * 2, symbols), after * 2)
            self.assertEqual(fold_indexed_stack_reloads(after, symbols), after)

    def test_split_base_keeps_carry_store_and_live_flags(self):
        tail = '; consume flags\npush af\ninc sp\n'
        for reg in 'bc':
            for offset, steps in ((0, 0), (1, 1), (5, 2), (127, 127)):
                source = self.split.replace('5(sp)', f'{offset}(sp)').replace(
                    'ld b,', f'ld {reg},').replace('add a,b', f'add a,{reg}').replace(
                    'dec hl\n' * 2, 'dec hl\n' * steps)
                expected = source.removesuffix('ld a,(hl)\n') + tail
                for mapping in ({'array': 0xc000}, {'array': 0xc1ff}, {'_array': 0xcf00}):
                    self.assertEqual(fold_indexed_stack_reloads(source + tail, mapping), expected)
                    self.assertEqual(fold_indexed_stack_reloads(expected, mapping), expected)

    def test_split_base_requires_exact_unsigned_index_and_stack_proof(self):
        for old, new in [('5(sp)', n + '(sp)') for n in ('1', '128', '-1', '05')] + [
                ('ld b,(hl)', 'ld b,(hl+)'), ('add a,b', 'add a,c'),
                ('add a,b', 'adc a,b'), ('ld e,a', 'ld d,a'), ('>_array', '>_other'),
                ('<_array', '<_array + 1'), ('adc a,#0x00', 'add a,#0x00'),
                ('adc a,#0x00', 'adc a,#0x01'), ('ld d,a', 'ld d,b'),
                ('dec hl', 'dec l'), ('ld a,(hl)', 'ld a,(hl+)'),
                ('ld (de),a', 'ld (de),b'), ('ld (de),a', 'ld (bc),a'),
                ('ld (de),a', 'ld (de),a\npop af')]:
            source = self.split.replace(old, new, 1)
            self.assertEqual(fold_indexed_stack_reloads(source, {'array': 0xc100}), source, source)

    def test_unresolved_shadowed_or_out_of_range(self):
        for fold, code, name, low, high in (
                (fold_indexed_hram_reloads, self.hram, 'index', 0xff80, 0xfffe),
                (fold_indexed_stack_reloads, self.split, 'array', 0xc000, 0xcf00),
                (fold_indexed_stack_reloads, self.stack, 'array', 0xc000, 0xcf00)):
            for symbols in ({}, {name: low - 1}, {name: high + 1}, {name: low, '_' + name: 0}):
                self.assertEqual(fold(code, symbols), code)
            for definition in (':', '::', ' = 0', ' .equ 0'):
                source = code + '_' + name + definition + '\n'
                self.assertEqual(fold(source, {name: low}), source)

    def test_every_instruction_boundary(self):
        for fold, code, symbols in (
                (fold_indexed_hram_reloads, self.hram, {'index': 0xff80}),
                (fold_indexed_stack_reloads, self.split, {'array': 0xcf00}),
                (fold_indexed_stack_reloads, self.stack, {'array': 0xc000})):
            ops = code.splitlines(True)
            for i in range(1, len(ops)):
                for barrier in ('004$:', '_entry::', '.db 0', 'call _f', 'ret', 'jp 004$',
                                'jr z,004$', 'inc c', 'pop bc', 'ld d,a', 'ld h,c', 'inc sp',
                                'ld (hl),a', 'ldh (_index+0),a', 'push af', 'adc a,b'):
                    source = ''.join(ops[:i] + [barrier + '\n'] + ops[i:])
                    self.assertEqual(fold(source, symbols), source, source)
                prefix = ''.join(ops[:i])
                self.assertEqual(fold(prefix, symbols), prefix)

    def test_hram_needs_same_index_preserved_register_and_dead_a(self):
        for old, new in [('ld l,c', 'ld l,b'), ('ld c,a', 'ld d,a'), ('ld h,#0x00', 'ld c,h'),
                         ('ld (hl+),a', 'ld (de),a'), ('ld (hl),d', 'ldh (_index+0),a'),
                         (self.read, 'ldh a,(_other+0)\n'), (self.kill, 'adc a,#0x00\n'),
                         (self.kill, 'ld a,(hl)\n'), (self.kill, 'push af\n'),
                         *[('126(sp)', n + '(sp)') for n in ('127', '128', '-1', '01')]]:
            code = self.hram.replace(old, new, 1)
            self.assertEqual(fold_indexed_hram_reloads(code, {'index': 0xff80, 'other': 0xff81}),
                             code, code)

    def test_stack_requires_bounded_destination_and_unchanged_byte(self):
        for old, new in [('ld l,(hl)', 'ld l,(hl+)'), ('ld h,#0x00', 'ld h,#0x01'),
                         ('add hl,de', 'add hl,bc'), ('ld d,h', 'ld d,l'),
                         ('ld (de),a', 'ld (bc),a'), ('ld (de),a', 'ld (de),b'),
                         ('ld a,(hl)', 'ld a,(hl+)'), ('+ 0', '+ 1'),
                         ('0(sp)', '-1(sp)'), ('127(sp)', '128(sp)')]:
            code = self.stack.replace(old, new, 1)
            self.assertEqual(fold_indexed_stack_reloads(code, {'array': 0xc000}), code, code)
