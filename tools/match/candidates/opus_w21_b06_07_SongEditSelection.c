extern unsigned char wClipboardType, wSelLeft, wSelTop, wSongCol, wSongRow, wSongScroll;
extern unsigned char wSongPasteCol, wSongPasteRow, SongColOffsets[], SongSelectionAttrs[];
extern volatile unsigned char hGameboyType;
extern volatile sfr unsigned char rVBK;
extern void DebugTrap(void) nonbanked;
extern void ComparePtrBytes(unsigned char *a, unsigned char *b) nonbanked;
extern void SongReadCellValue(void) nonbanked;
extern void CopyToBgTilemap(unsigned char x, unsigned char y, unsigned char width,
                            unsigned char height, unsigned char *src) nonbanked;
extern void DrawTileRun(unsigned char x, unsigned char y, unsigned char width,
                        unsigned char height, unsigned char tile) nonbanked;

void SongEditSelection(void) nonbanked {
    unsigned char col, left, top, right, bottom, y;
    if (wClipboardType != 4)
        return;
    if (wSelLeft >= 4)
        DebugTrap();
    if (wSongCol >= 4)
        DebugTrap();
    left = wSelLeft;
    right = wSongCol;
    ComparePtrBytes(&left, &right);
    top = wSelTop;
    bottom = wSongRow;
    ComparePtrBytes(&top, &bottom);
    if (top < wSongScroll)
        top = 0;
    else
        top -= wSongScroll;
    if (bottom > (unsigned char)(wSongScroll + 15))
        bottom = 16;
    else
        bottom = bottom - wSongScroll + 1;
    right++;
    wSongPasteCol = wSongCol;
    wSongPasteRow = wSongRow;
    for (wSongCol = left ? left - 1 : 0; wSongCol < (right == 4 ? 4 : right + 1); wSongCol++) {
        for (wSongRow = wSongScroll + (top ? top - 1 : 0);
             wSongRow < (unsigned char)(wSongScroll + (bottom == 16 ? 16 : bottom + 1)); wSongRow++) {
            if (wSongCol < left || wSongCol >= right ||
                wSongRow < (unsigned char)(wSongScroll + top) ||
                wSongRow >= (unsigned char)(wSongScroll + bottom))
                SongReadCellValue();
        }
    }
    wSongCol = wSongPasteCol;
    wSongRow = wSongPasteRow;
    for (col = left; col < right; col++) {
        y = top + 2;
        if (col >= 4)
            DebugTrap();
        if (y >= 18)
            DebugTrap();
        if ((unsigned char)(y + bottom - top - 1) >= 18)
            DebugTrap();
        if (hGameboyType) {
            rVBK = 1;
            CopyToBgTilemap(SongColOffsets[col], y, 2, bottom - top, SongSelectionAttrs);
            rVBK = 0;
        } else {
            DrawTileRun(SongColOffsets[col], y, 2, bottom - top, 2);
        }
    }
}
