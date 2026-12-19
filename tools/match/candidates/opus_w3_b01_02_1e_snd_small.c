extern volatile sfr unsigned char hSoundCh;
extern unsigned char wFxChannel;
extern unsigned char wCurrentScreen;
extern unsigned char wPlayMode;
extern unsigned char wLiveMode;
extern void SndSetupWaveTrigger(void) nonbanked;
extern void StopPlayback(void) nonbanked;

void SndRunFxSlot(void) nonbanked {
    unsigned char ch = wFxChannel;
    hSoundCh = ch & 0x03;
    SndSetupWaveTrigger();
}

void SndInitPlayState(void) nonbanked {
    wPlayMode = wCurrentScreen;
    wLiveMode = 0;
    StopPlayback();
}
