"""Safety boundaries for direct fallthrough and disjoint store forwarding."""
import unittest

from a_reloads import (fold_conditional_a_reloads, fold_guarded_hram_reloads,
                       fold_stack_forwards, fold_stack_updates, fold_store_zero_tests,
                       fold_wram_reloads, fold_zero_test_reloads)


class ReloadTests(unittest.TestCase):
    guard = 'cp #0x21\njp nc,002$\n'
    stack = 'lda hl,2(sp)\nld a,(hl)\n'
    high = 'ldh a,(_high+0)\n'
    fixed = 'ld hl,#_src + 0\n'
    store = fixed + 'ld a,(hl)\nldh (_high+0),a\n'
    indexed = (fixed + 'ld c,(hl)\nld a,#<_base\nadd a,c\nld e,a\n'
               'ld a,#>_base\nadc a,#0x00\nld d,a\nld a,#0x42\nld (de),a\n')
    symbols = {'src': 0xc500, 'base': 0xc1f0, 'high': 0xff80}

    def barriers(self, fold, source, *args):
        lines = source.splitlines(True)
        for gap in range(1, len(lines)):
            for op in ('call _f', 'ret', 'jp 002$', 'jr z,002$', '002$:', '_entry::',
                       '.db 0', 'push af', 'inc hl', 'inc c', 'inc a', 'ld (de),a'):
                changed = ''.join(lines[:gap] + [op + '\n'] + lines[gap:])
                with self.subTest(gap=gap, op=op):
                    self.assertEqual(fold(changed, *args), changed)

    def test_selective_mode_keeps_fresh_indirect_spills(self):
        test = 'xor a,a\nor a,(hl)\n'
        for fold in (fold_stack_forwards, fold_stack_updates, fold_zero_test_reloads):
            for offset in (0, 127):
                spill = f'lda hl,{offset}(sp)\nld (hl),a\n; test\n'
                for pair in ('bc', 'de', 'hl'):
                    prefix = f'ld a,({pair})\n' + spill
                    source = prefix + test + 'jp z,001$\n' + spill + test
                    expected = prefix + test + 'jp z,001$\n' + spill + '\tor\ta,a\n'
                    self.assertEqual(fold(source, keep_indirect_tests=True), expected)
                    self.assertEqual(fold(expected, keep_indirect_tests=True), expected)
                    self.assertEqual(fold(source), expected.replace(test, '\tor\ta,a\n'))
                for changed in ('inc a', '001$:', 'jp z,001$', 'call _f', 'ld a,b'):
                    prefix = f'ld a,(de)\n{changed}\n' + spill
                    self.assertEqual(fold(prefix + test, keep_indirect_tests=True),
                                     prefix + '\tor\ta,a\n')

    def test_saved_byte_test_preserves_store(self):
        for reg in 'bcde':
            prefix = f'ld {reg},a\nld (hl),{reg}\n; keep\n'
            source = prefix + 'or a,a\n'
            expected = prefix + f'\tor\ta,{reg}\n'
            self.assertEqual(fold_store_zero_tests(source, {}), expected)
            self.assertEqual(fold_store_zero_tests(expected, {}), expected)
            self.barriers(fold_store_zero_tests, source, {})
            for changed in (source.replace(f'(hl),{reg}', '(hl),a'),
                            source.replace('or a,a', 'or a,b'), source.replace('or ', 'and ')):
                self.assertEqual(fold_store_zero_tests(changed, {}), changed)

    def test_saved_byte_survives_only_in_the_other_pair(self):
        for pair in ('bc', 'de'):
            high, low = pair
            for reg in 'bcde':
                prefix = (f'ld {reg},a\ninc hl\nld {low},(hl)\ninc hl\nld {high},(hl)\n'
                          f'ld ({pair}),a\n')
                tail = f'; keep\nor a,{reg}\n'
                source = prefix + 'xor a,a\n' + tail
                expected = source if reg in pair else prefix + tail
                self.assertEqual(fold_store_zero_tests(source, {}), expected)
                self.assertEqual(fold_store_zero_tests(expected, {}), expected)
                self.barriers(fold_store_zero_tests, source, {})
                for changed in (source.replace('xor a,a', 'xor a,c'),
                                source.replace(f'ld {reg},a', f'ld {reg},b'),
                                source.replace(f'ld {high},(hl)', 'ld a,(hl)'),
                                source.replace('inc hl', 'inc bc')):
                    self.assertEqual(fold_store_zero_tests(changed, {}), changed)

    def test_fixed_byte_test_keeps_argument_reload(self):
        tail = 'jp z,002$\nld a,(hl)\npush af\n'
        for pair in ('bc', 'de'):
            prefix = self.fixed + f'ld a,(hl)\nld ({pair}),a\n'
            source = prefix + 'xor a,a\n; keep\nor a,(hl)\n' + tail
            expected = prefix + '; keep\n\tor\ta,a\n' + tail
            for mapping in ({'src': 0xc000}, {'_src': 0xcfff}):
                self.assertEqual(fold_store_zero_tests(source, mapping), expected)
                self.assertEqual(fold_store_zero_tests(expected, mapping), expected)
            self.barriers(fold_store_zero_tests, source[:-len(tail)], self.symbols)
            for mapping in ({}, {'src': 0xbfff}, {'src': 0xd000}, {'src': 0xff80},
                            {'src': 0xc001, '_src': 0xff00}):
                self.assertEqual(fold_store_zero_tests(source, mapping), source)
            for changed in (source + '_src::\n', source + '_src = 0xff80\n',
                            source.replace('+ 0', '+ 1'), source.replace('ld a,(hl)', 'ld a,(hl+)'),
                            source.replace('xor a,a', 'xor a,c'), source.replace('or a,(hl)', 'or a,e'),
                            source.replace('xor a,a', 'ld (hl),b\nxor a,a')):
                self.assertEqual(fold_store_zero_tests(changed, self.symbols), changed)

    def test_direct_stack_to_register(self):
        for guard in (self.guard, 'bit 2,a\njp z,001$\n'):
            for reg, high in [('c', 'b'), ('e', 'd')]:
                prefix = self.stack + guard
                tail = f'ld {high},#0x00\npush af\n'
                source = prefix + f'ld {reg},(hl)\n' + tail
                self.assertEqual(fold_conditional_a_reloads(source),
                                 prefix + f'\tld\t{reg},a\n' + tail)
        source = self.stack + self.guard + 'ld c,(hl)\nld b,#0x00\n'
        self.barriers(fold_conditional_a_reloads, source)
        for bad in ('128(sp)', '-1(sp)', '#_ptr'):
            changed = source.replace('2(sp)', bad)
            self.assertEqual(fold_conditional_a_reloads(changed), changed)

    def test_masked_comparison_preserves_live_copy_and_flags(self):
        for reg in 'bcde':
            prefix = f'and a,#0xAb\nld {reg},a\n; still in A\n'
            for test in ('cp #0x00', 'cp a,#0xFF', 'or a,a'):
                tail = f'{test}\njp nz,002$\npush af\n002$:\nld (hl),{reg}\n'
                source = prefix + f'ld a,{reg}\n' + tail
                expected = prefix + tail
                self.assertEqual(fold_conditional_a_reloads(source), expected)
                self.assertEqual(fold_conditional_a_reloads(expected), expected)

    def test_masked_comparison_requires_same_register_and_adjacent_test(self):
        source = 'and a,#0x03\nld c,a\nld a,c\ncp a,#0x02\n'
        self.barriers(fold_conditional_a_reloads, source)
        for old, new in [('ld c,a', 'ld b,a'), ('ld c,a', 'ld c,(hl)'),
                         ('ld a,c', 'ld a,b'), ('ld a,c', 'ld a,(hl)'),
                         ('ld a,c', 'pop af\nld a,c'), ('ld a,c', 'ld c,e\nld a,c'),
                         ('and a,#0x03', 'and a,b'), ('cp a,#0x02', 'sub a,#0x02')]:
            changed = source.replace(old, new)
            self.assertEqual(fold_conditional_a_reloads(changed), changed)

    def test_bit_fallthrough_preserves_test_branch_and_update(self):
        for bit in range(8):
            for cond in ('z', 'nz'):
                prefix = self.fixed + f'ld a,(hl)\nbit {bit}, a\njp {cond}, 002$\n; fallthrough\n'
                tail = 'push af\nadd a,#0xF0\nld (hl),a\n002$:\nret\n'
                for mapping in ({'src': 0xc000}, {'_src': 0xcfff}):
                    source = prefix + 'ld a,(hl)\n' + tail
                    self.assertEqual(fold_wram_reloads(source, mapping), prefix + tail)
                    self.assertEqual(fold_wram_reloads(prefix + tail, mapping), prefix + tail)

    def test_bit_requires_private_wram_and_direct_fallthrough(self):
        source = self.fixed + 'ld a,(hl)\nbit 4,a\njp z,002$\nld a,(hl)\n'
        self.barriers(fold_wram_reloads, source, self.symbols)
        for mapping in ({}, {'src': 0xbfff}, {'src': 0xd000}, {'src': 0xff00},
                        {'src': 0xc000, '_src': 0xff80}):
            self.assertEqual(fold_wram_reloads(source, mapping), source)
        for old, new in [('ld hl,', '_src = 0xff00\nld hl,'), ('+ 0', '+ 1'),
                         ('bit 4,a', 'res 4,a'), ('bit 4,a', 'bit 4,(hl)'),
                         ('bit 4,a', 'bit 8,a'), ('jp z,002$', 'jp 002$'),
                         ('jp z,002$', 'call z,002$'), ('jp z,002$', 'jp z,_other'),
                         ('ld a,(hl)', 'ld a,(hl+)')]:
            changed = source.replace(old, new, 1)
            self.assertEqual(fold_wram_reloads(changed, self.symbols), changed)
        for gap in ('001$:', 'ld h,c', 'ld a,e', 'pop af', 'ld (hl),c', 'inc (hl)'):
            changed = source.replace('002$\n', '002$\n' + gap + '\n')
            self.assertEqual(fold_wram_reloads(changed, self.symbols), changed)

    def test_private_hram_fallthrough(self):
        for condition in ('c', 'nc', 'z', 'nz'):
            prefix = self.high + f'cp a,#0x04\njp {condition}, 007$\n; fallthrough\n'
            tail = 'push af\n007$:\nret\n'
            for mapping in ({'high': 0xff80}, {'_high': 0xfffe}):
                self.assertEqual(fold_guarded_hram_reloads(prefix + self.high + tail, mapping),
                                 prefix + tail)

    def test_hram_requires_same_external_byte_and_guard(self):
        source = self.high + self.guard + self.high
        self.barriers(fold_guarded_hram_reloads, source, self.symbols)
        for mapping in ({}, {'high': 0xff7f}, {'high': 0xffff},
                        {'high': 0xff80, '_high': 0xff00}):
            self.assertEqual(fold_guarded_hram_reloads(source, mapping), source)
        for changed in (source.replace('cp', 'sub'), source.replace('jp nc,', 'jp '),
                        source.replace('_high', '_other', 1), source.replace('+0', '+1'),
                        source + '_high::\n', '_high = 0xff00\n' + source):
            self.assertEqual(fold_guarded_hram_reloads(changed, self.symbols), changed)

    def test_fixed_read_across_hram_write(self):
        for reg in 'bcde':
            source = self.store + f'ld {reg},(hl)\n'
            self.assertEqual(fold_wram_reloads(source, self.symbols),
                             self.store + f'\tld\t{reg},a\n')
        self.barriers(fold_wram_reloads, source, self.symbols)
        for mapping in ({'src': 0xc000}, {'high': 0xff80}, dict(self.symbols, high=0xff7f),
                        dict(self.symbols, high=0xffff), dict(self.symbols, src=0xd000)):
            self.assertEqual(fold_wram_reloads(source, mapping), source)
        for changed in (source + '_high .equ 0xff00\n', source.replace('+0', '+1'),
                        source.replace('ldh', 'ld'), source.replace('),a', '),b')):
            self.assertEqual(fold_wram_reloads(changed, self.symbols), changed)

    def test_indexed_requires_disjoint_full_unsigned_range(self):
        source = self.indexed + 'ld a,(hl)\n'
        for base, src in ((0xc000, 0xc100), (0xcf00, 0xceff),
                          (0xc1f0, 0xc1ef), (0xc1f0, 0xc2f0)):
            self.assertEqual(fold_wram_reloads(source, dict(base=base, src=src)),
                             self.indexed + '\tld\ta,c\n')
        for mapping in ({'src': 0xc500}, {'base': 0xc100}, dict(base=0xcf01, src=0xc000),
                        dict(base=0xbfff, src=0xc500), dict(base=0xc000, src=0xd000)):
            self.assertEqual(fold_wram_reloads(source, mapping), source)
        for offset in range(256):
            mapping = dict(base=0xc1f0, src=0xc1f0 + offset)
            self.assertEqual(fold_wram_reloads(source, mapping), source)

    def test_indexed_requires_exact_pointer_and_unmodified_c(self):
        source = self.indexed + 'ld a,(hl)\n'
        self.barriers(fold_wram_reloads, source, self.symbols)
        for old, new in [('>_base', '>_src'), ('add a,c', 'add a,b'), ('adc', 'add'),
                         ('0x00', '0x01'), ('ld d,a', 'ld c,a'), ('(de)', '(hl)'),
                         ('ld a,#0x42', 'ld c,#0x42'), ('ld c,(hl)', 'ld c,(hl+)'),
                         ('ld a,(hl)', 'ld a,(hl+)'), ('ld hl,', '_base::\nld hl,')]:
            changed = source.replace(old, new)
            self.assertEqual(fold_wram_reloads(changed, self.symbols), changed)
