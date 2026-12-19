extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;

extern unsigned char wCompByte, wCompProgress, wCompBank, wNameEditBuf[];
extern unsigned int wCompSrc;
extern void DebugTrap(void) nonbanked;
extern void FreeFileBlocks(unsigned char slot) nonbanked;
extern unsigned char FindFreeBlock(unsigned char *bank, unsigned int *address) nonbanked;
extern unsigned char CompressSong(void) nonbanked;
extern unsigned char DrawVerifyPanel(unsigned char slot) nonbanked;
extern void LoadFileListState(void) nonbanked;
extern void MigrateTempoProps(void) nonbanked;

unsigned char ClearFileName(unsigned char slot) nonbanked {
    unsigned char i;
    unsigned int p;
    if (slot >= 32) DebugTrap();
    p = (unsigned int)0xa000 + (unsigned int)(unsigned char)(slot << 3);
    for (i = 0; i < 8; ++i)
        WriteSongByte(4, p++, '?');
    wCompByte = slot;
    FreeFileBlocks(slot);
    wCompProgress = 0;
    i = FindFreeBlock(&wCompBank, &wCompSrc);
    if (i == 0 || !CompressSong()) {
        FreeFileBlocks(slot);
        return 0;
    }
    if (!DrawVerifyPanel(slot)) {
        FreeFileBlocks(slot);
        return 2;
    }
    i = ReadSongByte(4, (unsigned int)0xa140);
    if (i != 0xff)
        i = ReadSongByte(4, (unsigned int)0xa100 + i);
    if (wCompByte >= 32 && wCompByte != 0xff)
        DebugTrap();
    WriteSongByte(4, (unsigned int)0xa140, wCompByte);
    WriteSongByte(4, (unsigned int)0xa100 + wCompByte, i + 1);
    p = (unsigned int)0xa000 + (unsigned int)(unsigned char)(wCompByte << 3);
    for (i = 0; i < 8; ++i)
        WriteSongByte(4, p++, wNameEditBuf[i]);
    WriteSongByte(1, (unsigned int)0xbfc1, ' ');
    LoadFileListState();
    MigrateTempoProps();
    return 1;
}
