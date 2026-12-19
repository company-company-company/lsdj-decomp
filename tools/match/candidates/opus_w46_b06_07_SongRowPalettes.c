extern unsigned char wSongRow, wSongCol, wSongScroll;
extern unsigned char wShadowDigitPal, wShadowPal, wSelectDigitPal, wSelectPal;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern volatile unsigned char hGameboyType;

extern unsigned char IsBookmarked(unsigned char row) nonbanked;
extern unsigned char ReadSeqByte(unsigned char channel, unsigned char row) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawStringIndexed(unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern unsigned char MulU8(unsigned char x, unsigned char y) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;

void SongRowPalettes(unsigned char y) nonbanked {
    unsigned char marked = IsBookmarked(wSongRow);
    unsigned char value;
    unsigned char highlight, shadow, i;

    /* Row 2 starts the grid. Mask the byte directly to keep the four-row
     * stripe calculation in the same register as the column highlight. */
    highlight = wSongScroll + y;
    highlight -= 2;
    shadow = highlight & (unsigned char)4;
    if (shadow) {
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
    } else {
        hBgDigitPalette = wSelectDigitPal;
        hBgPalette = wSelectPal;
    }

    DrawHexByte(wSongRow);
    if (marked) {
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
    } else {
        hBgDigitPalette = 4;
        hBgPalette = 1;
    }

    for (i = 0; i < 4; ++i) {
        value = ReadSeqByte(i, wSongRow);
        DrawStringIndexed(' ');
        highlight = i == wSongCol;
        if (highlight) {
            hBgDigitPalette = wSelectDigitPal;
            hBgPalette = wSelectPal;
        }
        if (value & 0x80)
            DrawString("--");
        else
            DrawHexByte(value);
        if (highlight) {
            if (marked) {
                hBgDigitPalette = wShadowDigitPal;
                hBgPalette = wShadowPal;
            } else {
                hBgDigitPalette = 4;
                hBgPalette = 1;
            }
        }
    }

    if (hGameboyType) {
        DrawTextField(0, y, 2, shadow ? 1 : 2);
        DrawTextField(2, y, 12, marked);
        DrawTextField(MulU8(wSongCol, 3) + 3, y, 2, 3);
    }
}
