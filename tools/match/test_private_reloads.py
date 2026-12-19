import unittest

from private_reloads import fold_private_reloads


class PrivateReloadTests(unittest.TestCase):
    source = 'void draw(void) nonbanked { }'

    def fold(self, asm):
        return fold_private_reloads(asm, self.source, {'key': 0xc180, 'x': 0x4700, 'y': 0x5000})

    def test_stack_add(self):
        for path in ['add a,(hl)', 'ld (hl),e\nld a,e\ncp #0x80\njp c,1$\nadd a,#0x02']:
            asm = 'lda hl,4(sp)\n' + path + '\nld (hl),a\nld a,(hl)\n'
            self.assertEqual(self.fold(asm), asm.removesuffix('ld a,(hl)\n'))
            for bad in [asm.replace('4(sp)', '128(sp)'), asm.replace('ld a,(hl)', 'inc hl\nld a,(hl)')]:
                self.assertEqual(self.fold(bad), bad)

    def test_fallthrough(self):
        asm = """ld hl,#_key + 0
ld a,(hl)
cp a,#0x06
jp z,2$
1$:
ld hl,#_key + 0
ld c,(hl)
ld b,#0x00
ld a,c
"""
        self.assertTrue(self.fold(asm).endswith('ld\tc,a\nld b,#0x00\n'))
        for bad in [asm + 'jp 01$\n', asm.replace('_key', '_other'), asm.replace('cp ', 'sub ')]:
            self.assertEqual(self.fold(bad), bad)
        self.assertEqual(fold_private_reloads(asm, self.source, {'key': 0xff81}), asm)

    def test_bit_guard(self):
        asm = """lda hl,5(sp)
ld (hl),e
lda sp,2(sp)
ld c,e
ld a,c
bit 2,a
jp nz,3$
ld c,(hl)
ld a,c
and a,#0x0F
ld hl,#_key + 0
ld (hl),a
3$:
ld c,#0x01
"""
        result = self.fold(asm)
        self.assertIn('ld\ta,e', result)
        self.assertNotIn('ld a,c', result)
        for bad in [asm.replace('ld c,#', 'ld b,#'), asm.replace('nz,3$', 'nz,4$')]:
            self.assertEqual(self.fold(bad), bad)

    def test_shared_index(self):
        asm = """push bc
lda sp,-8(sp)
push bc
call _index
lda hl,9(sp)
ld (hl),e
lda sp,2(sp)
ld de,#_y + 0
ld l,(hl)
ld h,#0x00
add hl,de
ld e,l
ld d,h
ld a,(de)
lda hl,1(sp)
ld (hl),a
ld de,#_x + 0
lda hl,7(sp)
ld l,(hl)
ld h,#0x00
add hl,de
ld b,l
ld c,h
ld e,b
ld d,c
lda hl,2(sp)
ld l,(hl)
ld h,#0x00
add hl,de
ld e,l
ld d,h
ld a,(de)
ld c,a
lda hl,1(sp)
ld a,(hl)
lda sp,8(sp)
pop bc
ret
"""
        result = self.fold(asm)
        self.assertIn('ld\tc,e', result)
        self.assertIn('ld\ta,#<_x', result)
        self.assertIn('add\thl,bc', result)
        for bad in [asm.replace('1(sp)', '7(sp)'), asm.replace('pop bc', 'push bc'),
                    asm.replace('ld (hl),a', 'ld a,c'), asm.replace('ld b,l', 'ld b,h'),
                    asm.replace('lda sp,8(sp)', 'lda hl,7(sp)\nld a,(hl)\nlda sp,8(sp)')]:
            self.assertEqual(self.fold(bad), bad)
