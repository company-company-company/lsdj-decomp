extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;

extern unsigned char wFsCheckResult, wCompByte, wFileBlockIdx, wCompProgress;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern void DebugTrap(void) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;

unsigned char FindFreeBlock(unsigned char *bank, unsigned int *address) nonbanked {
    unsigned int p = (unsigned int)0xa141;
    unsigned int end = wFsCheckResult ? 0xa180 : 0xa200;
    if (wCompByte >= 32)
        DebugTrap();
    wFileBlockIdx = 1;
    while ((p - end) & (unsigned int)0x8000) {
        if (ReadSongByte(4, p) > 31) {
            WriteSongByte(4, p, wCompByte);
            *bank = (wFileBlockIdx >> 4) + 4;
            *address = (unsigned int)0xa000 + ((unsigned int)(wFileBlockIdx & 15) << 9);
            if (*bank < 4 || *bank >= 16)
                DebugTrap();
            if (*address < 0xa000 || *address >= 0xc000)
                DebugTrap();
            wVramCursor = 0x98ec;
            hBgDigitPalette = 4;
            hBgPalette = 1;
            DrawByte(++wCompProgress);
            return 1;
        }
        ++wFileBlockIdx;
        ++p;
    }
    return 0;
}
