extern unsigned char wChanFreqHiNoi[];
extern unsigned char wEnvStageNoi, wEnvSpeedNoi, wEnvCounterNoi, wEnvTargetNoi;
extern void TriggerNoise(void) nonbanked;
extern void SndSetupLfo(void) nonbanked;
extern unsigned char SndMapFxLow3(void) nonbanked;
extern unsigned char SndTriggerPU1Plus(void) nonbanked;

void SndStartEnvelopeNoi(void) nonbanked {
    if (wChanFreqHiNoi[0] & 0x40)
        TriggerNoise();
    wEnvStageNoi = 0;
    SndSetupLfo();
    if ((wEnvSpeedNoi = SndMapFxLow3())) {
        wEnvCounterNoi = wEnvSpeedNoi;
        wEnvTargetNoi = SndTriggerPU1Plus();
        wEnvStageNoi = 3;
    }
}
