extern unsigned char wSyncMode, wSyncTick, wSyncRun, wCurrentScreen, wButtons;
extern unsigned char wSyncStartRow, wSongRow, wSongCol, wPlayStartChan, wPlayStartRow;
extern unsigned char wChain, wChainRow, wPhrase, wPlayMode;
extern unsigned char wChanActive[], wChanChain[], wChanChainRow[], wChanPhrase[];
extern sfr unsigned char hSoundCh;
extern void SyncSetSendMode(void) nonbanked;
extern void SndSetChannelEnable(void) nonbanked;
extern void SndResetFxState(void) nonbanked;
extern void SndSyncStart(void) nonbanked;
extern void DebugTrap(void) nonbanked;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern void SndEnableLcdInts(void) nonbanked;

void SndCheckSyncState(void) nonbanked {
    unsigned char row;
    if (wSyncMode == 1 && wSyncTick == 0xff) {
        wSyncRun = wCurrentScreen == 4;
        SyncSetSendMode();
    }
    if (wButtons & 0x80)
        wSyncStartRow = wSongRow;
    else
        wSongRow = wSyncStartRow;
    SndSetChannelEnable();
    SndResetFxState();
    switch (wCurrentScreen) {
    case 4:
        SndSyncStart();
        break;
    case 3:
        wChanActive[wSongCol] = 1;
        wPlayStartChan = wSongCol;
        wPlayStartRow = wSongRow;
        hSoundCh = wSongCol;
        if (wChain & 0x80)
            DebugTrap();
        wChanChain[wSongCol] = wChain;
        wChanChainRow[wSongCol] = wChainRow - 1;
        row = wChainRow;
        if (SndGetChainPhrase(wChain, row) == 0xff)
            wChanChainRow[wSongCol] = 0xff;
        break;
    default:
        wChanActive[wSongCol] = 1;
        wPlayStartChan = wSongCol;
        wPlayStartRow = wSongRow;
        hSoundCh = wSongCol;
        wChanPhrase[wSongCol] = wPhrase;
    }
    wPlayMode = wCurrentScreen;
    SndEnableLcdInts();
}
