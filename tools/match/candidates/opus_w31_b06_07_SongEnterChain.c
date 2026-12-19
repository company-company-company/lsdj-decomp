/* SongShowCloneMsg labels the final message call within this routine. */
extern unsigned char wSongCol, wSongRow, wCloneMode;
extern unsigned char wColChain[], wColPhrase[], wPhraseCloneMap[2][16];
extern char TxtClonedChain[], TxtDeepClonedChain[];
extern void RestoreSelectionState(void), ShowOutOfMemory(void);
extern void IsSongChainUsed(void), AllocNextFreePhrase(void);
extern void SndGetChainPhrase(void), WriteChainPhrase(void), ClonePhraseAtCursor(void);
extern void ChainReadTrans(void), ChainReadChainCell(void);
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*address)(void)) nonbanked;
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
extern unsigned char FarCallArg2(unsigned char bank, unsigned int address,
                                 unsigned char a, unsigned char b) nonbanked;
extern void FarCallArg2V(unsigned char bank, unsigned int address,
                         unsigned char a, unsigned char b) nonbanked;
extern void FarCallArg3(unsigned char bank, unsigned int address,
                        unsigned char a, unsigned char b, unsigned char c) nonbanked;
extern void SongCellAddr(unsigned char col, unsigned char row, unsigned char value) nonbanked;
extern void ShowMessage(char *text) nonbanked;

unsigned char SongEnterChain(unsigned char chain) nonbanked {
    unsigned char copy, row, phrase, prior, mapped, clone;

    FarCallPointer(5, RestoreSelectionState);
    wColChain[wSongCol] = chain;
    copy = FarCallByte(0x1f, (unsigned int)IsSongChainUsed);
    if (copy == 0xff)
        return 0xff;

    for (row = 0; row < 16; ++row) {
        phrase = FarCallArg2(2, (unsigned int)SndGetChainPhrase, chain, row);
        if (!wCloneMode) {
            wPhraseCloneMap[0][row] = phrase;
            if (phrase != 0xff) {
                mapped = 0xff;
                for (prior = 0; prior < row; ++prior) {
                    if (!(unsigned char)(wPhraseCloneMap[0][prior] - phrase)) {
                        mapped = wPhraseCloneMap[1][prior];
                        break;
                    }
                }
                if (mapped != 0xff) {
                    FarCallArg3(0x1f, (unsigned int)WriteChainPhrase, copy, row, mapped);
                } else {
                    wColPhrase[wSongCol] = phrase;
                    clone = FarCallByte(1, (unsigned int)AllocNextFreePhrase);
                    if (clone == 0xff) {
                        FarCall(1, (unsigned int)ShowOutOfMemory);
                        return 0xff;
                    }
                    FarCallArg2V(6, (unsigned int)ClonePhraseAtCursor, phrase, clone);
                    FarCallArg3(0x1f, (unsigned int)WriteChainPhrase, copy, row, clone);
                    wPhraseCloneMap[1][row] = clone;
                }
            } else {
                FarCallArg3(0x1f, (unsigned int)WriteChainPhrase, copy, row, 0xff);
            }
        } else {
            FarCallArg3(0x1f, (unsigned int)WriteChainPhrase, copy, row, phrase);
        }
        phrase = FarCallArg2(6, (unsigned int)ChainReadTrans, chain, row);
        FarCallArg3(6, (unsigned int)ChainReadChainCell, copy, row, phrase);
    }
    SongCellAddr(wSongCol, wSongRow, copy);
    ShowMessage(wCloneMode ? TxtClonedChain : TxtDeepClonedChain);
    return copy;
}
