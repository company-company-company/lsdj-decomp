extern unsigned char wTempoMode;
extern void DrawString(const char *text) nonbanked;
extern void DrawFormat(const char *format, unsigned int value) nonbanked;
extern void DrawStringTile20(void) nonbanked;

void DrawTempo(unsigned int tempo) nonbanked {
    switch (wTempoMode) {
    case 1:
        DrawString("2X ");
        break;
    case 2:
        DrawString("3X ");
        break;
    case 3:
        DrawString("6X ");
        break;
    default:
        DrawFormat("%d", tempo);
        if (tempo < 100)
            DrawStringTile20();
        break;
    }
}

/* SDCC peephole for a stack word compared against a nonzero unsigned
   literal before a void call. Adding the negated threshold carries iff
   the word is at least the threshold. Both paths discard DE and HL.
replace {
xor a,a
lda hl,%1
ld a,(hl)
sbc a,#%2 ; 2
inc hl
ld a,(hl)
sbc a,#%3 ; 2
jp nc,%4
call %5
} by {
lda hl,%1
ld e,(hl)
inc hl
ld d,(hl)
ld hl,#-(%3*256+%2)
add hl,de
jp c,%4
call %5
}
*/
