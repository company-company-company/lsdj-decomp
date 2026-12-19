extern sfr unsigned char hSoundCh;
extern unsigned char wChanFxSlots[], wChanTable[], wChanDispNote[], wChanChord[], wChanVibShape[];
extern int wChanPitchRate[];
extern void SndSetupChanState5F5E(void) nonbanked;

void SndSetupWaveTrigger(void) nonbanked {
    unsigned char channel;
    SndSetupChanState5F5E();
    wChanFxSlots[hSoundCh] = 0;
    wChanFxSlots[hSoundCh + 4] = 0;
    wChanFxSlots[hSoundCh + 8] = 0;
    wChanPitchRate[hSoundCh] = 0;
    channel = hSoundCh;
    wChanTable[channel] = 0xff;
    wChanDispNote[channel] = 0;
    wChanChord[channel] = 0;
    wChanVibShape[channel] = 0;
}
