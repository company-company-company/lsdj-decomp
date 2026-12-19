extern unsigned char wChain;
extern unsigned char wSongRow;
extern unsigned char wSongCol;
extern unsigned char wChainRow;
extern unsigned int wMsgStrPtr;
extern unsigned char wLiveMode;
extern unsigned char wSongTableC0E0[4];
extern unsigned char wSongTableC170[4];
extern unsigned char wSongTableC200[4];
extern unsigned char ReadSeqByte(unsigned char channel,
                                 unsigned char step) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void DrawChainScreen(void) nonbanked;

unsigned char ChainScreenEnter(unsigned char column) nonbanked {
    unsigned char savedChain = wChain;
    unsigned char savedRow = wSongRow;

    if (column >= 4)
        DebugTrap();
    wMsgStrPtr = 0;
    if (wLiveMode && wSongTableC0E0[column]) {
        wChain = wSongTableC170[column];
        wSongRow = wSongTableC200[column];
    } else {
        wChain = ReadSeqByte(column, wSongRow);
        while (wChain == 0xff && wSongRow) {
            --wSongRow;
            wChain = ReadSeqByte(column, wSongRow);
        }
    }
    if (wChain & 0x80) {
        wChain = savedChain;
        wSongRow = savedRow;
        return 0;
    }
    wSongCol = column;
    DrawChainScreen();
    return 1;
}
