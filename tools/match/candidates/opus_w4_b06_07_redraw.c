extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned int wVramCursor;
extern unsigned char wPartialRedrawDone;
extern void SongReadRow(void) nonbanked;
extern void SongDrawRowNum(void) nonbanked;
extern void SongDrawColumnValues(void) nonbanked;
extern void SongDrawCellHw(void) nonbanked;

void SongRedrawRow(void) nonbanked {
    SongReadRow();
    SongDrawRowNum();
    hBgDigitPalette = 4;
    hBgPalette = 1;
    wVramCursor = 0x9842;
    SongDrawColumnValues();
    SongDrawCellHw();
    wPartialRedrawDone = 1;
}
