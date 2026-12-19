/* Bank $1F phrase-cell field drawing from the PhraseColLayout table. */

extern unsigned char wPhraseRow;
extern unsigned char wPhraseDrawMode;
extern unsigned char PhraseCols[0x10];
extern unsigned char PhraseX[5];
extern unsigned char PhraseAltX[5];
extern unsigned char PhraseWidth[5];
extern unsigned char PhraseSpecialWidth[5];
extern unsigned char PhrasePalette[5];
extern unsigned char PhraseSpecialPalette[5];

extern void DebugTrap(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void InstrHReadCursorCell(unsigned char col, unsigned char row) nonbanked {
    signed char x;
    unsigned char y;
    unsigned char palette;
    unsigned char width;

    x = PhraseX[col];
    y = row + 2;

    if (wPhraseDrawMode) x += 3;
    if (x < 0) return;
    if (wPhraseRow & 0xf0) DebugTrap();
    width = PhraseCols[row];
    if (width == 0xfe || width == 0xff) {
        width = PhraseSpecialWidth[col];
        palette = PhraseSpecialPalette[col];
    } else {
        x = PhraseAltX[col];
        width = PhraseWidth[col];
        palette = PhrasePalette[col];
    }
    DrawTextField(x, y, width, palette);
}
