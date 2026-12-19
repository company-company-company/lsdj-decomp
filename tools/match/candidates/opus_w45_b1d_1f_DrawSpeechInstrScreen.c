extern unsigned char wCurrentScreen;
extern char TxtTypeSpeech[];
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned int wVramCursor;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void UiDrawTextHw(void) nonbanked;
extern void DrawAllChanStatus(void) nonbanked;
extern void InstrScreenFrame(void) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void DrawInstrParamField(void) nonbanked;

void DrawSpeechInstrScreen(void) nonbanked {
    unsigned char *text;
    unsigned char row;
    unsigned char col;
    unsigned char character;

    wCurrentScreen = 11;
    FarCall(1, (unsigned int)UiDrawTextHw);
    FarCall(31, (unsigned int)DrawAllChanStatus);
    wCurrentScreen = 6;
    FarCall(3, (unsigned int)InstrScreenFrame);
    hBgDigitPalette = 4;
    hBgPalette = 1;
    wVramCursor = 0x9840;
    DrawString(TxtTypeSpeech);
    text = (unsigned char *)0xbdd0;
    for (row = 4; (unsigned int)row < 18u; row++) {
        GetTilemapAddr(0, row);
        if ((unsigned char)row & 1) {
            hBgDigitPalette = wShadowDigitPal;
            hBgPalette = wShadowPal;
        } else {
            hBgDigitPalette = 4;
            hBgPalette = 1;
        }
        for (col = 0; col < 3; col++) {
            character = ReadSongByte(0, (unsigned int)text);
            if (!character) break;
            DrawStringIndexed(character);
            text++;
        }
        for (; col < 3; col++) {
            DrawStringIndexed(' ');
            text++;
        }
    }
    DrawInstrParamField();
}

/* Compare a zero-extended stack byte in BC against a positive word limit.
   Adding its negative carries exactly on >=. Reload the stack address for
   the fallthrough argument load. The exit path calls a void routine.
replace {
lda hl,%1
ld c,(hl)
ld b,#0x00
xor a,a
ld a,c
sbc a,#%2 ; 2
ld a,b
sbc a,#%3 ; 2
jp nc,%4
ld a,(hl)
push af
} by {
lda hl,%1
ld c,(hl)
ld b,#0x00
ld hl,#-(%3*256+%2)
add hl,bc
jp c,%4
lda hl,%1
ld a,(hl)
push af
}
*/

/* A Boolean stored two stack slots below the compared byte is still in A.
   OR A sets the same flags as clearing A and ORing the copy.
replace {
rla
dec hl
dec hl
ld (hl),a
xor a,a
or a,(hl)
} by {
rla
dec hl
dec hl
ld (hl),a
or a,a
}
*/
