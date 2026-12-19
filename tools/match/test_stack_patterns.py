"""Straight-line stack folds must preserve live registers and memory order."""
import unittest

from a_reloads import fold_adjacent_stack_decrements, fold_stack_register_tests


class StackPatternTests(unittest.TestCase):
    decrement = ('lda hl,0(sp)\nld (hl),a\nlda hl,1(sp)\nld d,h\nld e,l\n'
                 'ld a,(de)\nld b,a\ndec b\nlda hl,7(sp)\nld a,(hl)\n')
    spill = 'lda hl,0(sp)\nld (hl),c\nxor a,a\nor a,(hl)\n'

    def check_barriers(self, fold, source):
        lines = source.splitlines(True)
        for pos in range(1, len(lines)):
            for gap in ('001$:', '_entry::', 'jp nz,001$', 'jr 001$', 'call _f',
                        'ret', '.db 1', 'unknown', 'ld h,b', 'ld l,e', 'inc hl',
                        'ld (hl+),a', 'inc sp', 'push af', 'pop de', 'inc (hl)'):
                with self.subTest(pos=pos, gap=gap):
                    changed = ''.join(lines[:pos] + [gap + '\n'] + lines[pos:])
                    self.assertEqual(fold(changed), changed)

    def test_neighbor_decrement(self):
        for offset in (0, 23, 126):
            for pair, dest in (('de', 'b'), ('de', 'c'), ('bc', 'd'), ('bc', 'e')):
                setup = f'lda hl,{offset}(sp)\n'
                pointer = f'ld {pair[0]},h\nld {pair[1]},l\n'
                tail = 'lda hl,127(sp)\nld a,(hl)\n'
                source = (setup + f'ld (hl),a\n; neighbor\nlda hl,{offset + 1}(sp)\n'
                          + pointer + f'ld a,({pair})\nld {dest},a\ndec {dest}\n' + tail)
                prefix = setup + '\tld\t(hl+),a\n; neighbor\n'
                body = f'\tld\ta,(hl)\n\tadd\ta,#0xFF\n\tld\t{dest},a\n' + tail
                kill = f'ld {pair},#0x0123\n'
                for suffix in ('', kill, 'jp z,001$\n' + kill, '001$:\n' + kill,
                               'call _f\n' + kill, f'push {pair}\n' + kill,
                               f'ld {pair[0]},a\n', f'ld {pair[1]},a\n'):
                    with self.subTest(pair=pair, dest=dest, suffix=suffix):
                        expected = prefix + ('' if suffix == kill else pointer) + body + suffix
                        self.assertEqual(fold_adjacent_stack_decrements(source + suffix), expected)
                        self.assertEqual(fold_adjacent_stack_decrements(expected), expected)

    def test_decrement_requires_adjacent_slots_and_dead_accumulator_and_flags(self):
        self.check_barriers(fold_adjacent_stack_decrements, self.decrement)
        for before, after in (
                ('0(sp)', '00(sp)'), ('0(sp)', '-1(sp)'), ('1(sp)', '2(sp)'),
                ('0(sp)', '1(sp)'), ('lda hl,0(sp)', 'ld hl,#_ptr'),
                ('ld (hl),a', 'ld (hl),c'), ('ld d,h', 'ld d,l'), ('ld e,l', 'ld e,a'),
                ('ld a,(de)', 'ld a,(bc)'), ('ld b,a\ndec b', 'ld e,a\ndec e'),
                ('dec b', 'dec c'), ('lda hl,7(sp)', 'ld hl,#0x0000'),
                ('lda hl,7(sp)', 'jr c,001$'), ('ld a,(hl)', 'adc a,(hl)'),
                ('ld a,(hl)', 'push af'), ('ld a,(hl)', '')):
            changed = self.decrement.replace(before, after)
            self.assertEqual(fold_adjacent_stack_decrements(changed), changed)
        overflow = self.decrement.replace('0(sp)', '127(sp)').replace('1(sp)', '128(sp)')
        self.assertEqual(fold_adjacent_stack_decrements(overflow), overflow)

    def test_register_test_preserves_all_prior_stores(self):
        indexed = ('ld a,(hl)\nadd a,#0xFF\nld b,a\nadd a,a\nld c,a\n'
                   'ld a,#<_array\nadd a,c\nld e,a\nld a,#>_array\nadc a,#0x00\n'
                   'ld d,a\nld a,#0x00\nld (de),a\ninc de\nld (de),a\n')
        for reg in 'bcde':
            for body in ('', indexed):
                prefix = f'lda hl,127(sp)\n{body}ld (hl),{reg}\n'
                tail = 'jp nz,009$\nld a,(hl)\n'
                source = prefix + 'xor a,a\n; test\nor a,(hl)\n' + tail
                expected = prefix + f'\tld\ta,{reg}\n; test\n\tor\ta,{reg}\n' + tail
                self.assertEqual(fold_stack_register_tests(source), expected)
                self.assertEqual(fold_stack_register_tests(expected), expected)

    def test_register_test_needs_private_stack_address_and_fresh_value(self):
        self.check_barriers(fold_stack_register_tests, self.spill)
        for setup in ('', 'ld hl,#_io', 'ld hl,#0xFF00', 'lda hl,128(sp)',
                      'lda hl,-1(sp)', 'lda hl,01(sp)', 'lda hl,1(sp)\nadd hl,de'):
            changed = self.spill.replace('lda hl,0(sp)', setup)
            self.assertEqual(fold_stack_register_tests(changed), changed)
        for op in ('ld c,a', 'ld (de),a', 'ld (hl),b', 'ld a,(hl)', 'inc c', 'add a,b'):
            for before in ('xor a,a', 'or a,(hl)'):
                changed = self.spill.replace(before, op + '\n' + before)
                self.assertEqual(fold_stack_register_tests(changed), changed)
        for old, new in (('xor a,a', 'xor a,c'), ('or a,(hl)', 'or a,b'),
                         ('(hl),c', '(hl),a'), ('(hl),c', '(hl),l')):
            changed = self.spill.replace(old, new)
            self.assertEqual(fold_stack_register_tests(changed), changed)
