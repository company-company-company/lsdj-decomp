extern unsigned char wFileCursor, wFileScroll, wFileNameBuf[], wTopBarStr[], *wTopBarMarkPtr;
extern const unsigned char TxtEmpty2[];
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void CountFileBlocks(void) nonbanked;
extern void CopyFileName(unsigned char slot) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void strcpy(unsigned char *dest, const unsigned char *src) nonbanked;

void LoadFileListState(void) nonbanked {
    unsigned char version, mark, i;
    mark = ReadSongByte(1, (unsigned int)0xbfc1);
    wFileCursor = ReadSongByte(4, (unsigned int)0xa140);
    CountFileBlocks();
    if (wFileCursor == 0xff) {
        wFileScroll = 0;
        wFileCursor = 0;
        strcpy(wTopBarStr, TxtEmpty2);
        wTopBarMarkPtr = wTopBarStr + 7;
        return;
    }
    i = 0;
    if (wFileCursor > 31)
        wFileCursor = 0;
    CopyFileName(wFileCursor);
    while (i < 8 && wFileNameBuf[i]) {
        wTopBarStr[i] = wFileNameBuf[i];
        ++i;
    }
    wTopBarStr[i++] = '.';
    version = ReadSongByte(4, (unsigned int)0xa100 + wFileCursor);
    if (version & 0xf0) {
        wTopBarStr[i] = (version >> 4) + '0';
        if ((version >> 4) > 9)
            wTopBarStr[i] += 7;
        version = version & 0x0f;
        if (version > 9)
            version += 7;
        ++i;
        wTopBarStr[i] = (unsigned char)(version + '0');
        ++i;
        wTopBarMarkPtr = wTopBarStr + i;
        wTopBarStr[i++] = mark;
        wTopBarStr[i] = 0;
    } else {
        wTopBarStr[i] = version + '0';
        if (version > 9)
            wTopBarStr[i] += 7;
        ++i;
        wTopBarMarkPtr = wTopBarStr + i;
        wTopBarStr[i++] = mark;
        wTopBarStr[i] = 0;
    }
    if (i >= 13)
        DebugTrap();
}
