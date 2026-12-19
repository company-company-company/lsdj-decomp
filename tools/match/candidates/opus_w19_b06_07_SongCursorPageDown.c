extern unsigned char wCursorMode, wSongScroll, wSongRow;
extern void SongReadCellValue(void) nonbanked;
extern void SongFindNextRow(void) nonbanked;
extern void SongRedrawRow(void) nonbanked;
extern void SongDrawCellHw(void) nonbanked;

unsigned char SongCursorPageDown(void) nonbanked {
    if (wCursorMode == 4)
        return 0;
    SongReadCellValue();
    SongFindNextRow();
    if ((unsigned char)(wSongRow - wSongScroll) >= 16) {
        wSongScroll += 16;
        if ((wSongScroll & 0xf0) >= 0xb0)
            wSongScroll = 0xb0;
        SongRedrawRow();
    } else {
        SongDrawCellHw();
    }
    return 1;
}
