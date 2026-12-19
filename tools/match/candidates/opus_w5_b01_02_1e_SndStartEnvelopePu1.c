extern unsigned char wChanFreqHi[];
extern unsigned char wEnvStagePu1, wEnvSpeedPu1, wEnvCounterPu1, wEnvTargetPu1;
extern void TriggerPU1(void) nonbanked;
extern void SndSetupLfo(void) nonbanked;
extern unsigned char SndMapFxLow3(void) nonbanked;
extern unsigned char SndTriggerPU1Plus(void) nonbanked;

void SndStartEnvelopePu1(void) nonbanked {
    if (wChanFreqHi[0] & 0x40)
        TriggerPU1();
    wEnvStagePu1 = 0;
    SndSetupLfo();
    if ((wEnvSpeedPu1 = SndMapFxLow3())) {
        wEnvCounterPu1 = wEnvSpeedPu1;
        wEnvTargetPu1 = SndTriggerPU1Plus();
        wEnvStagePu1 = 3;
    }
}
