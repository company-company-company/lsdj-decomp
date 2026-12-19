extern unsigned char wPhraseDrawMode;
extern unsigned char PhraseCols[0x10];
extern unsigned char PhraseX[5];
extern unsigned char PhraseAltX[5];
extern unsigned char PhraseWidth[5];
extern unsigned char PhraseSpecialWidth[5];
extern unsigned char wDrawTextScratch;
extern unsigned char hGameboyType;
extern void DebugTrap(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;

void DrawPhraseCellValue(unsigned char col, unsigned char row) nonbanked {
    signed char x = PhraseX[col];
    unsigned char note;
    if (row & 0xf0) DebugTrap();
    if (wPhraseDrawMode) x += 3;
    if (x < 0) return;
    note = PhraseCols[row];
    /* Stage the width in WRAM before passing it to the renderer. */
    if (note == 0xfe || note == 0xff) {
        DrawTextField(x, row + 2,
                      (wDrawTextScratch = PhraseSpecialWidth[col], wDrawTextScratch),
                      hGameboyType ? 3 : 2);
    } else {
        DrawTextField(PhraseAltX[col], row + 2,
                      (wDrawTextScratch = PhraseWidth[col], wDrawTextScratch),
                      hGameboyType ? 3 : 2);
    }
}
