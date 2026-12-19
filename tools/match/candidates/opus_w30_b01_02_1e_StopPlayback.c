extern unsigned char wPlayMode, wSongRow, wLiveMode, wCurrentScreen;
extern unsigned char wChanActive[], wChanFxSlots[], wChanDispNote[], wChanNextSongRow[];
extern volatile sfr unsigned char rAUDENA;
extern sfr unsigned char hSoundCh;
extern void SndStopAllIfIdle(void) nonbanked;
extern void SndSetupChanState5F5E(void) nonbanked;
extern void MemSet(void *dst, unsigned char value, unsigned int count) nonbanked;
extern void ClearSprites012(void) nonbanked;
extern void SndCheckSyncState(void) nonbanked;
extern void SyncStopTransport(void) nonbanked;

void StopPlayback(void) nonbanked {
    unsigned char mode = wPlayMode;
    unsigned char row = wSongRow;
    if (wLiveMode) {
        SndStopAllIfIdle();
        return;
    }
    rAUDENA = 0;
    hSoundCh = wPlayMode = 0;
    for (; hSoundCh < 4; ++hSoundCh)
        if (wChanActive[hSoundCh])
            SndSetupChanState5F5E();
    MemSet(wChanActive, 0, 8);
    MemSet(wChanFxSlots, 0, 12);
    MemSet(wChanDispNote, 0, 4);
    MemSet(wChanNextSongRow, 0xff, 4);
    ClearSprites012();
    if (mode != wCurrentScreen)
        SndCheckSyncState();
    else
        SyncStopTransport();
    wSongRow = row;
}
