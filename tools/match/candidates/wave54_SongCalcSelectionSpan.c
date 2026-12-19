/* Insert the selected rows and paste the clipboard into the gap. */
extern unsigned char wSelLeft, wSelRight, wSelTop, wSelBottom, wSongCol, wSongScroll;
extern volatile unsigned char wSongRow;
extern char TxtPastedChains[];
extern void AdjustBookmarksOnInsert(unsigned char first, unsigned char last) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void SongWriteSramBytes(unsigned int source, unsigned int destination, unsigned char count) nonbanked;
extern unsigned char GetScreenScratchCell2(unsigned char col, unsigned char row) nonbanked;
extern void SongCellAddr(unsigned char col, unsigned char row, unsigned char chain) nonbanked;
extern void ShowMessage(char *message) nonbanked;

void SongCalcSelectionSpan(void) nonbanked {
    unsigned char col, row, shift = 0, height;
    unsigned char *source, *last;
    unsigned char width;
    width = wSelRight - wSelLeft;
    if (width == 1)
        shift = wSelLeft - wSongCol;
    height = wSelBottom - wSelTop;
    if (!wSelLeft && wSelRight == 4)
        AdjustBookmarksOnInsert(wSongRow, wSongRow + height);
    if ((unsigned char)(wSongRow + height) < 0xbf) {
        for (col = wSelLeft; col < wSelRight; col++) {
            last = (unsigned char *)0xb58c + (unsigned char)(col - shift);
            source = last - ((unsigned int)height << 2);
            if ((unsigned int)last <= (unsigned int)0xb28f)
                DebugTrap();
            if ((unsigned int)last > (unsigned int)0xb58f)
                DebugTrap();
            row = (unsigned int)192 - (unsigned char)(wSongRow + height);
            SongWriteSramBytes((unsigned int)source, (unsigned int)last, row);
        }
    }
    for (row = 0; row < height; row++) {
        for (col = wSelLeft; col < wSelRight; col++)
            SongCellAddr(col - shift, wSongRow, GetScreenScratchCell2(col, row));
        if (wSongRow == 0xbf)
            break;
        wSongRow++;
        if ((wSongRow - wSongScroll) & 0xf0)
            wSongScroll++;
    }
    if (width > 1 || height > 1)
        ShowMessage(TxtPastedChains);
}
