extern unsigned char wCursorMode, wSongScroll, wSongRow;
extern void SongReadCellValue(void) nonbanked;
extern void SongFindPrevRow(void) nonbanked;
extern void SongRedrawRow(void) nonbanked;
extern void SongDrawCellHw(void) nonbanked;

unsigned char SongCursorPageUp(void) nonbanked {
    if (wCursorMode == 4)
        return 0;
    SongReadCellValue();
    SongFindPrevRow();
    if (wSongRow < wSongScroll) {
        wSongScroll -= 16;
        if ((wSongScroll & 0xf0) == 0xf0)
            wSongScroll = 0;
        SongRedrawRow();
    } else {
        SongDrawCellHw();
    }
    return 1;
}
