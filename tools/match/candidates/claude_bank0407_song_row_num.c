/* Bank 07: draw the song row-number column (bookmark-aware on CGB). */

extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
extern unsigned char hGameboyType;
extern unsigned char wSongScroll;
extern unsigned char *wVramCursor;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned char wSelectDigitPal;
extern unsigned char wSelectPal;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;
extern unsigned char IsBookmarked(unsigned char row) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;

void SongDrawRowNum(void) nonbanked {
    unsigned char i;
    unsigned char row;

    if (hGameboyType) {
        row = wSongScroll;
        for (i = 2; i != 0x12; i++, row++) {
            DrawTextField(0, i, 2, ((char)row & 4) ? 1 : 2);
            DrawTextField(2, i, 0x0c, IsBookmarked(row));
        }
    }
    wVramCursor = (unsigned char *)0x9840;
    row = wSongScroll;
    i = 0x10;
    while (i--) {
        if ((char)row & 4) {
            BgDigitPalette = wShadowDigitPal;
            BgPalette = wShadowPal;
        } else {
            BgDigitPalette = wSelectDigitPal;
            BgPalette = wSelectPal;
        }
        DrawHexByte(row);
        wVramCursor += 0x1e;
        row++;
    }
}
