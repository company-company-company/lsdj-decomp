extern unsigned char wSongCol, wSongRow, wSongScroll;
extern unsigned char SongColOffsets[];
extern void DebugTrap(void) nonbanked;
extern unsigned char IsBookmarked(unsigned char row) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;

void SongReadCellValue(void) nonbanked {
    unsigned char x, y, palette;
    x = SongColOffsets[wSongCol];
    y = wSongRow + 2;
    y -= wSongScroll;
    palette = IsBookmarked(wSongRow);
    if (y >= 0x12)
        DebugTrap();
    DrawTextField(x, y, 2, palette);
}
