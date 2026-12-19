import unittest

from branch_patterns import fold_unsigned_word_limits
from register_layout import fold_register_layout


class RegisterLayoutTests(unittest.TestCase):
    def test_recolor(self):
        source = 'void f(void) nonbanked { }'
        for block, result, live in [
            ('ld c,a\nld b,c\nxor a,a\nld a,c', 'ld\tb,a\nxor a,a\n\tld\ta,b', 'c'),
            ('ld c,e\nlda hl,3(sp)\nld (hl),c', 'ld\t(hl),e', 'c'),
            ('ld c,e\nld de,#_x\nld a,c\nld (de),a', 'ld\tb,e', 'b'),
            ('ld b,e\nxor a,a\nor a,b\njp nz,2$\nld de,#_x\nld a,(de)\nld c,a\n2$:',
             'or\ta,c', 'b'),
            ('ld c,a\ninc c\nlda hl,1(sp)\nld a,(hl)\npush af\ninc sp\nld a,c',
             'inc\tb', 'c'),
        ]:
            with self.subTest(block=block):
                asm = block + '\npop bc\nret\n'
                self.assertIn(result, fold_register_layout(asm, source))
                for barrier in ['ld a,' + live, 'jp 999$', 'unknown']:
                    bad = block + '\n' + barrier + '\npop bc\nret\n'
                    self.assertEqual(fold_register_layout(bad, source), bad)

    def test_pair(self):
        source = 'void f(void) nonbanked { }'
        asm = """___f_start:
ld a,b
add a,#0x05
ld c,a
ld a,#0x00
adc a,#0xC0
ld b,a
ld a,(bc)
ld e,a
ld a,(hl)
ld d,a
sbc a,d
jp nc,1$
ld a,(hl)
ld (bc),a
1$:
pop bc
ret
"""
        result = fold_register_layout(asm, source)
        self.assertIn('ld\ta,(de)', result)
        self.assertIn('ld\t(de),a', result)
        for bad in [asm.replace('ld e,a', 'ld a,e'), asm.replace('pop bc', 'push bc'),
                    asm.replace('1$:', '1$:\nld a,d'), asm.replace('nc,1$', 'nc,2$')]:
            self.assertEqual(fold_register_layout(bad, source), bad)
        self.assertEqual(fold_register_layout(asm, source.replace('void f', 'int f')), asm)

    def test_guarded_update(self):
        source = 'extern void draw(void) nonbanked; unsigned char f(void) nonbanked { }'
        asm = """ld hl,#_row + 0
ld c,(hl)
ld b,#0x00
xor a,a
ld a,#0x13
sbc a,c
ld a,#0x00
sbc a,b
jp c,7$
inc (hl)
call _draw
7$:
ld e,#0x01
jp 8$
8$:
lda sp,4(sp)
pop bc
ret
"""
        result = fold_unsigned_word_limits(asm, {}, source)
        self.assertIn('add\thl,bc\njp c,7$\nld hl,#_row + 0\ninc (hl)', result)
        for bad in [asm.replace('inc (hl)', 'ld (hl),a'), asm.replace('call _draw', 'call _f'),
                    asm.replace('pop bc', 'ld e,a')]:
            self.assertEqual(fold_unsigned_word_limits(bad, {}, source), bad)

    def test_guard_and_loop_copies(self):
        source = 'void f(void) nonbanked { }'
        for block, result, change in [
            ('ld b,e\nlda sp,2(sp)\nld a,b\ncp #0x10\njp nc,1$\nld c,#0x00\nld e,b\n1$:',
             'ld c,#0x00\n1$:', ('ld a,b', 'inc e')),
            ('ld a,(hl)\nadd a,#0x02\nld b,a\nld (hl),b\njp 1$\n1$:',
             'ld\t(hl),c', ('1$:', '1$:\nld a,c')),
            ('ld c,a\nxor a,a\nld a,#0xFF\nsbc a,b\nld a,#0x7F\nsbc a,c\njp c,1$\n'
             'call _trap\n1$:\nld hl,#_index\nld c,(hl)\nld a,#0x20\nadd a,c\nld e,a\nld d,b',
             'jp\tnc,1$', ('ld e,a', 'ld a,d')),
        ]:
            asm = block + '\npop bc\nret\n'
            self.assertIn(result, fold_register_layout(asm, source))
            bad = asm.replace(*change)
            self.assertEqual(fold_register_layout(bad, source), bad)

    def test_private_frame(self):
        source = 'void f(void) nonbanked { }'
        for body, result, change in [
            ('lda hl,1(sp)\nld (hl+),a\nld (hl),b\nlda hl,3(sp)\nld (hl),c',
             'lda\tsp,-4(sp)', ('ld (hl),c', 'ld c,(hl)')),
            ('lda hl,3(sp)\nld (hl),a\nld c,a\nld a,#0x07\npush af\ninc sp\n'
             'ld a,c\npush af\ninc sp\ncall _foo\nlda sp,2(sp)',
             'ld\ta,(hl)', ('call _foo', 'ld a,c')),
            ('push bc\nlda hl,4(sp)\nld (hl),e\nlda sp,2(sp)\nld c,e\nld a,c\n'
             'rl a\nrl a\nand a,#0xFC\ndec hl\nld (hl),a\nlda hl,3(sp)\nld c,a\nld (hl),c',
             'lda\thl,1(sp)', ('0xFC', '0xFF')),
            ('1$:\nlda hl,1(sp)\nld (hl),a\njp z,2$\nld a,(de)\nld c,a\nadd a,#0x02\n'
             'lda hl,3(sp)\nld (hl),a\nld hl,#_ptr\nld e,(hl)\ninc hl\nld d,(hl)\n'
             'lda hl,3(sp)\nld a,(hl)\nld (de),a\njp 1$\n2$:',
             'lda\thl,1(sp)', ('1$:\nlda hl,1(sp)\nld (hl),a', '1$:\nlda hl,1(sp)\nld a,(hl)')),
        ]:
            asm = 'push bc\nlda sp,-5(sp)\n' + body + '\nlda sp,5(sp)\npop bc\nret\n'
            with self.subTest(body=body):
                self.assertIn(result, fold_register_layout(asm, source))
                bad = asm.replace(*change)
                self.assertEqual(fold_register_layout(bad, source), bad)
                self.assertEqual(fold_register_layout(asm, source.replace('{', '{ p = &x;')), asm)
