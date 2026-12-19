import unittest

from a_reloads import fold_conditional_a_reloads, fold_wram_reloads
from match_function import relocated_code_map


class SpillTests(unittest.TestCase):
    def test_adjacent_index(self):
        source = """lda hl,7(sp)
ld (hl+),a
ld c,(hl)
ld b,#0x00
ld a,#<_Table
add a,c
ld e,a
ld a,#>_Table
adc a,b
ld d,a
ld a,(de)
ld c,a
dec hl
ld a,(hl)
push af
inc sp
ld a,c
push af
inc sp
call _draw
lda sp,2(sp)
ld c,#<_next
ld b,#>_next
"""
        result = fold_conditional_a_reloads(source)
        self.assertIn('ld\tde,#_Table + 0', result)
        self.assertEqual(result.count('lda hl,7(sp)'), 2)
        for old, new in [('7(sp)', '127(sp)'), ('>_Table', '>_Other'),
                         ('ld b,#>_next', 'push bc'), ('ld c,(hl)', 'inc hl')]:
            changed = source.replace(old, new)
            self.assertEqual(fold_conditional_a_reloads(changed), changed)

    def test_private_data(self):
        source = """.area _DATA
_F_sloc1_1_0:
.ds 1
.area _HOME
ld hl,#_F_sloc1_1_0 + 0
ld (hl),d
xor a,a
or a,(hl)
"""
        mapping = {'area:_DATA': 0xc000}
        self.assertTrue(fold_wram_reloads(source, mapping).endswith('ld\ta,d\n\tor\ta,d\n'))
        for changed in [source.replace('.ds 1', '.ds 2'), source.replace('sloc', 'user'),
                        source.replace('xor', 'inc hl\nxor')]:
            self.assertEqual(fold_wram_reloads(changed, mapping), changed)
        for bad in [{}, {'area:_DATA': 0xd000}]:
            self.assertEqual(fold_wram_reloads(source, bad), source)

    def test_explicit_area_relocation(self):
        obj = 'A _HOME size 2\nA _DATA size 2\nT 00 00 01 00\nR 00 00 00 00 00 02 01 00'
        def link(symbols):
            return relocated_code_map('0000 01 00', obj, 0x4000, symbols, (0, 2))
        self.assertEqual(link({'area:_DATA': 0xc120}), {0: 0x21, 1: 0xc1})
        with self.assertRaisesRegex(SystemExit, 'unresolved area'):
            link({'_DATA': 0xc120})
