extern unsigned char wSongScroll, wSongReadBuf[], wUsedTableMap[], wSongReadBuf2[], wSongReadBuf3[];
extern void ReadSongBytes(unsigned char bank, unsigned char *address, unsigned char *dst) nonbanked;

void SongReadRow(void) nonbanked {
    unsigned char *address = (unsigned char *)0xb290 + ((unsigned int)wSongScroll << 2);
    ReadSongBytes(0, address, wSongReadBuf);
    ReadSongBytes(0, address + 16, wUsedTableMap);
    ReadSongBytes(0, address + 32, wSongReadBuf2);
    ReadSongBytes(0, address + 48, wSongReadBuf3);
}
