extern sfr unsigned char hSoundCh;
extern unsigned char wPlayMode, wChanCmdVal[], wTableHopDone, wChanInstrWav[];
extern unsigned char wSongCol, wPhrase, wSeqNoteLatch, wRetrigStep[];
extern unsigned char *wPtrPhrase, *wPtrPhraseRow, *wPtrChainRow;
extern unsigned char wChanSongRow[], wChanChain[], wChanActive[];
extern void SndInitPlayState(void) nonbanked;
extern void SndSplitPhraseNibbles(void) nonbanked;
extern void AdvanceCurChanCursors(unsigned char count) nonbanked;
extern unsigned char ReadChainPhrase(void) nonbanked;
extern unsigned char SndUpdateChanAltPath(void) nonbanked;
extern unsigned char ReadSongChain(void) nonbanked;
extern void AdvanceSongRow(void) nonbanked;
extern void SndQueueSyncByte(void) nonbanked;
extern void SndChanStateMachine(void) nonbanked;
extern void SndSetupChanState5F5E(void) nonbanked;
extern void SndReadChainTranspose(void) nonbanked;

unsigned char SndAdvanceChanPos(void) nonbanked {
    unsigned char mode = wPlayMode;
    unsigned char hop = wChanCmdVal[hSoundCh];
    if (hop == 0xff) {
        SndInitPlayState();
        return 2;
    }
    if (wTableHopDone++)
        return 0;
    if ((hop & 0xf0) != 0) {
        unsigned char *counter = &wChanInstrWav[hSoundCh];
        if (!*counter)
            *counter = hop >> 4;
        else if (!(*counter = *counter - 1))
            return 0;
        mode = 1;
    } else if (wPlayMode == 1 && wSongCol == hSoundCh) {
        *wPtrPhrase = wPhrase;
    }
    *wPtrPhraseRow = hop & 15;
    SndSplitPhraseNibbles();
    wSeqNoteLatch = *wPtrPhraseRow;
    if (wSeqNoteLatch)
        AdvanceCurChanCursors(wSeqNoteLatch);
    switch (mode) {
    case 4:
        ++*wPtrChainRow;
        if (wRetrigStep[hSoundCh] || ReadChainPhrase() == 0xff || *wPtrChainRow == 16) {
            wRetrigStep[hSoundCh] = 0;
            *wPtrChainRow = 0;
            if (SndUpdateChanAltPath()) {
                ++wChanSongRow[hSoundCh];
                wChanChain[hSoundCh] = ReadSongChain();
                AdvanceSongRow();
            }
            SndQueueSyncByte();
        }
        SndChanStateMachine();
        *wPtrPhrase = ReadChainPhrase();
        if (*wPtrPhrase == 0xff) {
            wChanActive[hSoundCh] = 0;
            SndSetupChanState5F5E();
        }
        SndSplitPhraseNibbles();
        *wPtrPhraseRow = wSeqNoteLatch;
        if (wSeqNoteLatch)
            AdvanceCurChanCursors(wSeqNoteLatch);
        SndReadChainTranspose();
        break;
    case 3:
        ++*wPtrChainRow;
        if (ReadChainPhrase() == 0xff || *wPtrChainRow == 16)
            *wPtrChainRow = 0;
        *wPtrPhrase = ReadChainPhrase();
        SndSplitPhraseNibbles();
        *wPtrPhraseRow = wSeqNoteLatch;
        if (wSeqNoteLatch)
            AdvanceCurChanCursors(wSeqNoteLatch);
        SndReadChainTranspose();
        break;
    }
    return 1;
}
