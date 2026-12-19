extern volatile sfr unsigned char rDIV;
extern unsigned char wPlayRestartPending, wSongRow, wSyncTxByte, wSyncMode;
extern unsigned char wSpeechWord, wSpeechFrameTicks, wWavPlayMode, wChanActive[];
extern unsigned char wKbdNoteInjected, wKbdNoteQueued;
extern void SeedRandom16(unsigned int seed) nonbanked;
extern void SndStepAllChannels(void) nonbanked;
extern void SndRunChannelFxSlots(void) nonbanked;
extern void SndSetupWaveChannel(void) nonbanked;
extern void SndLoadWaveFrame(void) nonbanked;
extern void SndWaveRetrigDispatch(void) nonbanked;
extern void SndUpdateAllChannels(void) nonbanked;

void SndTick(void) nonbanked {
    if (wPlayRestartPending) {
        wSyncTxByte = wSongRow;
        SeedRandom16(rDIV);
    } else {
        SndStepAllChannels();
        SndRunChannelFxSlots();
        SndSetupWaveChannel();
        if (wSpeechWord && wSpeechFrameTicks != 0xff)
            SndLoadWaveFrame();
        if (wWavPlayMode && wChanActive[2])
            SndWaveRetrigDispatch();
    }
    SndUpdateAllChannels();
    if (wPlayRestartPending) {
        wPlayRestartPending = 0;
        if (wSyncMode == 3 || wSyncMode == 6) {
            SndTick();
        }
    }
    if (wKbdNoteInjected) {
        wKbdNoteInjected = 0;
        wKbdNoteQueued = 0;
    }
}
