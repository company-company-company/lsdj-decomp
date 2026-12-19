import unittest

from store_literals import fold_constant_stores


class StoreLiteralTests(unittest.TestCase):
    def test_word_stores_preserve_pointer_increment_and_both_writes(self):
        for value in range(256):
            prefix = f'ld a,#0x{value:02X}\nld (de),a\n\tinc\tde ; high byte\n'
            store = 'ld (de),a\n'
            source = prefix + f'ld a,#{value}\n' + store
            folded = fold_constant_stores(source)
            self.assertEqual(folded, prefix + store)
            self.assertEqual(fold_constant_stores(folded), folded)
            different = prefix + f'ld a,#{255 - value}\n' + store
            self.assertEqual(fold_constant_stores(different), different)

    def test_word_store_barriers(self):
        for barrier in ('00101$:', 'call _f', 'jp nz,00101$', 'jr 00101$',
                        'ld a,(de)', 'pop af', 'inc a', 'adc a,e', 'inc (hl)',
                        'inc de_extra', '.dw 0', 'unknown'):
            for middle in (barrier + '\ninc de', 'inc de\n' + barrier):
                source = f'ld a,#0x00\nld (de),a\n{middle}\nld a,#0x00\nld (de),a\n'
                self.assertEqual(fold_constant_stores(source), source)

    def test_long_store_run(self):
        source = ''.join(f'ld de,#0x{address:04x}\nld a,#0x00\nld (de),a\n'
                         for address in range(0xdd00, 0xdd60, 4))
        result = fold_constant_stores(source)
        self.assertEqual(result.count('ld a,#0x00'), 1)
        self.assertEqual(result.count('ld (de),a'), 24)
        self.assertEqual(fold_constant_stores(result), result)

    def test_barriers(self):
        for barrier in ['label:', 'call _callee', 'jp target', 'jr z,target',
                        'ld a,(hl)', 'ld a,b', 'inc a', 'xor a,a',
                        '.db 0x00', 'ret', 'pop af']:
            with self.subTest(barrier=barrier):
                source = f'ld a,#0x00\n{barrier}\nld a,#0x00\n'
                self.assertEqual(fold_constant_stores(source), source)

    def test_memory_is_not_a_literal(self):
        source = 'ld a,(hl)\nld (de),a\nld de,#0xdd04\nld a,(hl)\n'
        self.assertEqual(fold_constant_stores(source), source)

    def test_different_literals_and_flags(self):
        source = 'ld a,#0x00\nld (de),a\nld de,#0xdd04\nld a,#0x01\n'
        self.assertEqual(fold_constant_stores(source), source)
        # Unknown instructions conservatively stop propagation even when
        # they only change flags. No flags-producing operation is removed.
        source = 'ld a,#0x00\ncp a,#0x00\nld a,#0x00\n'
        self.assertEqual(fold_constant_stores(source), source)


if __name__ == '__main__':
    unittest.main()
