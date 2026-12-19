int Abs16(int value) nonbanked {
    if (value < 0)
        return -value;
    return value;
}

/* SDCC peephole for a signed stack word tested before negation.
   Biasing the word with XOR 0x8000 and adding 0x8000 carries iff
   the original word is nonnegative. DE and HL are scratch here.
   The input names the high byte, so reload the low byte for SBC.
replace {
lda hl,%1
ld a,(hl)
bit 7,a
jp z,%2
xor a,a
dec hl
ld a,#0x00
sbc a,(hl)
} by {
lda hl,-1+%1
ld e,(hl)
inc hl
ld a,(hl)
xor a,#0x80
ld d,a
ld hl,#0x8000
add hl,de
jp c,%2
xor a,a
lda hl,-1+%1
ld a,#0x00
sbc a,(hl)
}
*/
