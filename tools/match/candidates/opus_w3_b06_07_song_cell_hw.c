extern unsigned char wSongCol, wSongRow, wSongScroll, hGameboyType;
extern unsigned char SongColOffsets[];
extern void DebugTrap(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;

void SongDrawCellHw(void) nonbanked {
    unsigned char y = wSongRow + 2 - wSongScroll;
    if (y >= 0x12)
        DebugTrap();
    DrawTextField(SongColOffsets[wSongCol], y, 2, hGameboyType ? 3 : 2);
}
