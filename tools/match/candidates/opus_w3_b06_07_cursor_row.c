extern unsigned char wSongRow, wSongScroll;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void SongRowPalettes(unsigned char row) nonbanked;

void SongDrawCursorRow(void) nonbanked {
    unsigned char row = wSongRow + 2 - wSongScroll;
    GetTilemapAddr(0, row);
    SongRowPalettes(row);
}
