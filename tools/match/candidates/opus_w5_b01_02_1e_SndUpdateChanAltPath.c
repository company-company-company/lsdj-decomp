extern sfr unsigned char hSoundCh, rAUDENA;
extern unsigned char wPlayMode, wChanStopPending[], wChanNextSongRow[];
extern void SndReadChainRow(void) nonbanked;
extern void SndDeactivateChannel(void) nonbanked;
extern void SndSetupChanState5F5E(void) nonbanked;
extern unsigned char SndAnyChannelActive(void) nonbanked;
extern void SyncStopTransport(void) nonbanked;
extern void SndEnterSongRow(void) nonbanked;

unsigned char SndUpdateChanAltPath(void) nonbanked {
    SndReadChainRow();
    if (wChanStopPending[hSoundCh]) {
        SndDeactivateChannel();
        SndSetupChanState5F5E();
        if (!SndAnyChannelActive()) {
            rAUDENA = 0;
            wPlayMode = 0;
            SyncStopTransport();
        }
        return 0;
    }
    if (wChanNextSongRow[hSoundCh] != 0xff) {
        SndEnterSongRow();
        return 0;
    }
    return 1;
}
