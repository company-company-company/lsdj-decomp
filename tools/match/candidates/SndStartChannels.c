extern unsigned char wPlayMode, wPlayChanFirst, wPlayChanLast, wSongRow;
extern unsigned char wChanNextSongRow[], wRetrigState[];
extern volatile sfr unsigned char hSoundCh;
extern void SndCheckChanMode(void) nonbanked;
extern void SndStartChanFromRow(void) nonbanked;
extern unsigned char SndAnyChannelActive(void) nonbanked;
extern void SndSetChannelEnable(void) nonbanked;
extern void SndResetFxState(void) nonbanked;
extern void SndEnableLcdInts(void) nonbanked;
extern void SyncStartTransport(void) nonbanked;
extern void MemSet(unsigned char *dest, unsigned char value, unsigned int size) nonbanked;

void SndStartChannels(void) nonbanked {
    wPlayMode = 0;
    SndCheckChanMode();
    for (hSoundCh = wPlayChanFirst; hSoundCh < wPlayChanLast + 1; ++hSoundCh) {
        wChanNextSongRow[hSoundCh] = wSongRow;
        SndStartChanFromRow();
    }
    if (SndAnyChannelActive()) {
        MemSet(wRetrigState, 0, 4);
        MemSet(wChanNextSongRow, 0xff, 4);
        SndSetChannelEnable();
        SndResetFxState();
        SndEnableLcdInts();
        SyncStartTransport();
        wPlayMode = 4;
    }
}
