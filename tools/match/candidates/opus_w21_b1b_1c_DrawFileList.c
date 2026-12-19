/* Bank 1C $55F1-$57AB: draw the visible file-slot list. */
extern unsigned char wFileScroll, wFileDrawIdx;
extern unsigned char wFileBlockCounts[32];
extern unsigned char wShadowDigitPal, wShadowPal;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern unsigned char FileFindSlotEnd(void) nonbanked;
extern void CountFileBlocks(void) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawStringIndexed(unsigned char value) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern unsigned int StringLength(const char *text) nonbanked;
extern void GetTilemapAddr(unsigned char row, unsigned char column) nonbanked;
extern const char TxtEmpty3[];
extern unsigned char wFileNameBuf[8];
extern void CopyFileName(unsigned char slot) nonbanked;

void DrawFileList(void) nonbanked {
    unsigned char row = 0;
    unsigned char slot = wFileScroll;
    unsigned char active = ReadSongByte(4, (unsigned char *)0xa140);
    unsigned char limit = FileFindSlotEnd() + 1;
    unsigned char blocks, version, padding;
    CountFileBlocks();
    hBgDigitPalette = 4;
    hBgPalette = 1;
    wVramCursor = 0x9880;
    while (row < 12 && slot < 32) {
        blocks = wFileBlockCounts[slot];
        if (slot == limit)
            break;
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
        DrawHexByte(slot);
        hBgDigitPalette = 4;
        hBgPalette = 1;
        DrawStringIndexed(slot == active ? '*' : ' ');
        if (blocks) {
            version = ReadSongByte(4, (unsigned char *)0xa100 + (unsigned int)slot);
            CopyFileName(slot);
            DrawString((const char *)wFileNameBuf);
            DrawStringIndexed('.');
            DrawByte(version);
            if (!(version & 0xf0))
                DrawStringTile20();
            padding = 9 - StringLength((const char *)wFileNameBuf);
            while (padding--)
                DrawStringTile20();
            if (!(blocks & 0xf0))
                DrawStringTile20();
            DrawByte(blocks);
        } else {
            DrawString(TxtEmpty3);
        }
        wVramCursor += 15;
        ++row;
        ++slot;
    }
    if (row < 12) {
        unsigned char next = row + wFileScroll;
        if (next < 32) {
            GetTilemapAddr(0, row + 4);
            hBgDigitPalette = wShadowDigitPal;
            hBgPalette = wShadowPal;
            DrawHexByte(next);
            hBgDigitPalette = 4;
            hBgPalette = 1;
            if (active == next)
                DrawStringIndexed('*');
            else
                DrawStringTile20();
            DrawString(TxtEmpty3);
        }
    }
    wFileDrawIdx = row + wFileScroll;
    if (wFileDrawIdx == 32)
        --wFileDrawIdx;
}
