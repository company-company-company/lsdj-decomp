extern unsigned char wLiveMode;
extern unsigned char wSongRow;
extern unsigned char wChainRow;
extern unsigned char wSongCol;
extern unsigned char wChain;
extern unsigned char wPhrase;
extern unsigned char wChanActive[4];
extern unsigned char wChanChain[4];
extern unsigned char wChanPhrase[4];
extern unsigned char wChanChainRow[4];
extern unsigned char wChanSongRow[4];
extern char *wMsgStrPtr;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSeqByte(unsigned char col, unsigned char row) nonbanked;
extern unsigned char FarCallArg2(unsigned char bank, void *address,
                                 unsigned char first, unsigned char second) nonbanked;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern void InstrHReadCursorCellAt(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawPhraseScreen(void) nonbanked;
extern void ScreenPreDraw(void) nonbanked;

unsigned char CanEnterSongCol(unsigned char col) nonbanked {
    unsigned char chain;
    unsigned char row;
    unsigned char phrase;

    if (col >= 4) DebugTrap();
    wMsgStrPtr = 0;
    if (wLiveMode && wChanActive[col]) {
        chain = wChanChain[col];
        if (chain & 0x80) return 0;
        phrase = wChanPhrase[col];
        if (phrase & 0x80) return 0;
        row = wChanChainRow[col];
        if (row & 0xf0) return 0;
        wSongRow = wChanSongRow[col];
    } else {
        chain = ReadSeqByte(col, wSongRow);
        if (chain & 0x80) return 0;
        row = wChainRow;
        /* Pass the bank-local code address as a 16-bit far-call argument. */
        phrase = FarCallArg2(2, (void *)(unsigned int)SndGetChainPhrase, chain, wChainRow);
        while (phrase == 0xff && row) {
            row--;
            phrase = FarCallArg2(2, (void *)(unsigned int)SndGetChainPhrase, chain, row);
        }
        if (phrase == 0xff) return 0;
    }
    InstrHReadCursorCellAt();
    wSongCol = col;
    wChain = chain;
    wChainRow = row;
    wPhrase = phrase;
    FarCall(4, (unsigned int)DrawPhraseScreen);
    FarCall(30, (unsigned int)ScreenPreDraw);
    return 1;
}
