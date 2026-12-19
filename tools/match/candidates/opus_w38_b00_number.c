extern void DrawStringIndexed(unsigned char digit) nonbanked;

void DrawNumber(unsigned int value, unsigned int base, unsigned char isSigned) nonbanked {
    if (isSigned && (int)value < 0) {
        DrawStringIndexed('-');
        value = -value;
    }
    if (value >= base)
        DrawNumber(value / base, base, 0);
    DrawStringIndexed("0123456789ABCDEF"[value % base]);
}

/* SDCC peephole for a signed word loaded into BC. Carry from
   (BC ^ 0x8000) + 0x8000 is the complement of the sign bit.
   Preserve BC for subsequent arithmetic. DE and HL are dead on both edges.
replace {
ld c,(hl)
inc hl
ld b,(hl)
ld a,b
bit 7,a
jp z,%1
} by {
ld c,(hl)
inc hl
ld b,(hl)
ld e,c
ld a,b
xor a,#0x80
ld d,a
ld hl,#0x8000
add hl,de
jp c,%1
}
*/
