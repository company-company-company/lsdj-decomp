/* Frame tiles use an identity map. Text glyphs begin at ASCII space. */
extern unsigned char hGameboyType;
extern const unsigned char *wStringSrc;
extern const unsigned char StringBase[], IdentityCharMap[];
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringIndexed(unsigned char ch) nonbanked;

void BuildOverwritePrompt(void) nonbanked {
    unsigned char col, row;

    for (col = 3; (unsigned int)col < 15; ++col) {
        row = 4;
        wStringSrc = (const unsigned char *)((unsigned int)StringBase + (unsigned int)(-' '));
        for (; (unsigned int)row < 11; ++row) {
            wStringSrc = IdentityCharMap;
            hBgPalette = hGameboyType ? 0x48 : 0xd2;
            DrawTextField(col, row, 1, 0);
            GetTilemapAddr(col, row);
            if (col == 3) {
                if (row == 4) DrawStringIndexed(0);
                else if ((unsigned int)row == 10) DrawStringIndexed(3);
                else DrawStringIndexed(7);
            } else if ((unsigned int)col == 14) {
                if (row == 4) DrawStringIndexed(1);
                else if ((unsigned int)row == 10) DrawStringIndexed(2);
                else DrawStringIndexed(5);
            } else if (row == 4) {
                DrawStringIndexed(4);
            } else if ((unsigned int)row == 10) {
                DrawStringIndexed(6);
            } else {
                hBgDigitPalette = 4;
                hBgPalette = 1;
                DrawStringIndexed(2);
            }
        }
    }
    wStringSrc = (const unsigned char *)((unsigned int)StringBase + (unsigned int)(-' '));
    hBgDigitPalette = 4;
    hBgPalette = 1;
}

/* Unsigned word comparison after widening a byte into a stack word.
   The positive limit is negated so carry means >=. DE is scratch and
   the next stack slot is two bytes beyond the widened value.
replace {
lda hl,%1
ld (hl+),a
ld (hl),#0x00
xor a,a
dec hl
ld a,(hl)
sbc a,#%2 ; 2
inc hl
ld a,(hl)
sbc a,#%3 ; 2
jp nc,%4
inc hl
ld (hl),%5
} by {
lda hl,%1
ld (hl+),a
ld (hl),#0x00
dec hl
ld e,(hl)
inc hl
ld d,(hl)
ld hl,#-(%3*256+%2)
add hl,de
jp c,%4
lda hl,2+%1
ld (hl),%5
}
*/

/* For a materialized < result, invert that carry bit. The stored byte
   is still in A when the loop condition is tested.
replace {
lda hl,%1
ld (hl+),a
ld (hl),#0x00
xor a,a
dec hl
ld a,(hl)
sbc a,#%2 ; 2
inc hl
ld a,(hl)
sbc a,#%3 ; 2
ld a,#0x00
rla
inc hl
ld (hl),a
xor a,a
or a,(hl)
} by {
lda hl,%1
ld (hl+),a
ld (hl),#0x00
dec hl
ld e,(hl)
inc hl
ld d,(hl)
ld hl,#-(%3*256+%2)
add hl,de
ld a,#0x00
rla
xor a,#0x01
lda hl,2+%1
ld (hl),a
or a,a
}
*/

/* Store a relocated base plus a word displacement directly, without
   staging the two bytes in dead BC. LD preserves the low-byte carry.
replace {
ld c,#<%1
ld b,#>%1
ld a,c
add a,#%2
ld c,a
ld a,b
adc a,#%3
ld b,a
ld hl,#%4 + 0
ld (hl),c
inc hl
ld (hl),b
} by {
ld a,#<%1
add a,#%2
ld hl,#%4 + 0
ld (hl),a
ld a,#>%1
adc a,#%3
inc hl
ld (hl),a
}
*/

/* Sink the constant pointer store past two independent loop-invariant
   equality tests. Each diamond has one entry and only touches stack
   locals. This keeps HL on the initialized byte so the adjacent local
   can be reached with INC. A and HL are dead at the loop header.
replace {
ld (hl),#%5
ld a,#<%1
add a,#%2
ld hl,#%4 + 0
ld (hl),a
ld a,#>%1
adc a,#%3
inc hl
ld (hl),a
lda hl,%6
ld a,(hl) ; 2
cp a,#%7
jp nz,%8
ld a,#0x01
jr %9
%8:
xor a,a
%9:
lda hl,%10
ld (hl+),a
ld a,(hl) ; 2
cp a,#%11
jp nz,%12
ld a,#0x00 ; 2
or a,a
jp nz,%12
ld a,#0x01
jr %13
%12:
xor a,a
%13:
lda hl,%14
ld (hl),a
} by {
ld (hl),#%5
inc hl
ld a,(hl) ; 2
cp a,#%7
jp nz,%8
ld a,#0x01
jr %9
%8:
xor a,a
%9:
lda hl,%10
ld (hl+),a
ld a,(hl) ; 2
cp a,#%11
jp nz,%12
ld a,#0x00 ; 2
or a,a
jp nz,%12
ld a,#0x01
jr %13
%12:
xor a,a
%13:
lda hl,%14
ld (hl),a
ld a,#<%1
add a,#%2
ld hl,#%4 + 0
ld (hl),a
ld a,#>%1
adc a,#%3
inc hl
ld (hl),a
}
*/
