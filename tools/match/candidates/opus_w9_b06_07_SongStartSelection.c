extern unsigned char wClipboardType, wCursorMode, wSongCol, wSongRow, wSongScroll;
extern unsigned char wSelLeft, wSelRight, wSelTop, wSelBottom, wSongSelRow;
extern char TxtCutChains[], TxtCopyChains[];
extern void ComparePtrBytes(unsigned char *a, unsigned char *b) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void SongReadCellValue(void) nonbanked;
extern unsigned char ReadSeqByte(unsigned char col, unsigned char row) nonbanked;
extern void GetScreenScratchCell(unsigned char col, unsigned char row,
                                 unsigned char chain) nonbanked;
extern void SongCheckGlyphTables(unsigned int src, unsigned int dst) nonbanked;
extern void SongCellAddr(unsigned char col, unsigned char row, unsigned char value) nonbanked;
extern void AdjustBookmarksOnDelete(unsigned char start, unsigned char end) nonbanked;
extern void ShowMessage(char *text) nonbanked;
extern void SongScrollToCursor(void) nonbanked;
extern void SongRedrawRow(void) nonbanked;

void SongStartSelection(unsigned char cut) nonbanked {
    unsigned char count;
    unsigned char *source, *dest;

    if (wClipboardType != 4)
        return;
    wCursorMode = 2;
    wSelRight = wSongCol;
    wSelBottom = wSongRow;
    ComparePtrBytes(&wSelLeft, &wSelRight);
    ComparePtrBytes(&wSelTop, &wSelBottom);
    if ((unsigned char)(wSelRight - wSelLeft) >= 6)
        DebugTrap();
    if ((unsigned char)(wSelBottom - wSelTop) >= 42)
        DebugTrap();
    ++wSelRight;
    ++wSelBottom;
    for (wSongCol = wSelLeft; (unsigned char)(wSongCol - wSelRight); ++wSongCol) {
        if (wSongCol >= 6)
            DebugTrap();
        for (wSongRow = wSelTop; (unsigned char)(wSongRow - wSelBottom); ++wSongRow) {
            if ((unsigned char)(wSongRow - wSongScroll) < 16)
                SongReadCellValue();
            GetScreenScratchCell(wSongCol, wSongRow - wSelTop,
                                 ReadSeqByte(wSongCol, wSongRow));
        }
        if (cut) {
            count = wSelBottom - wSelTop;
            dest = (unsigned char *)0xb290 + ((unsigned int)wSelTop << 2);
            dest += wSongCol;
            source = dest + ((unsigned int)count << 2);
            SongCheckGlyphTables((unsigned int)source, (unsigned int)dest);
            while (count) {
                SongCellAddr(wSongCol, (unsigned char)(192U - (unsigned int)count), 0xff);
                --count;
            }
        }
    }
    if (cut && !wSelLeft && wSelRight == 4)
        AdjustBookmarksOnDelete(wSelTop, wSelBottom);
    ShowMessage(cut ? TxtCutChains : TxtCopyChains);
    wSongCol = wSelLeft;
    wSongRow = cut ? wSelTop : wSongSelRow;
    SongScrollToCursor();
    SongRedrawRow();
}
