extern unsigned char wChanFreqHiPu2[];
extern unsigned char wEnvStagePu2, wEnvSpeedPu2, wEnvCounterPu2, wEnvTargetPu2;
extern void TriggerPU2(void) nonbanked;
extern void SndSetupLfo(void) nonbanked;
extern unsigned char SndMapFxLow3(void) nonbanked;
extern unsigned char SndTriggerPU1Plus(void) nonbanked;

void SndStartEnvelopePu2(void) nonbanked {
    if (wChanFreqHiPu2[0] & 0x40)
        TriggerPU2();
    wEnvStagePu2 = 0;
    SndSetupLfo();
    if ((wEnvSpeedPu2 = SndMapFxLow3())) {
        wEnvCounterPu2 = wEnvSpeedPu2;
        wEnvTargetPu2 = SndTriggerPU1Plus();
        wEnvStagePu2 = 3;
    }
}
