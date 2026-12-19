extern volatile sfr unsigned char rSB;
extern volatile sfr unsigned char rSC;
extern unsigned char wSyncInGate;
extern unsigned char wSyncInPulses;
extern unsigned char wPlayMode;
extern unsigned char wAnaInPulseCount;
extern unsigned char wSyncMode2;
extern unsigned int wAnaInStepLen;
extern unsigned int wAnaInStepAccum;
extern unsigned char wAnaInPrevPlayMode;
extern void SendByteStep(void) nonbanked;

void SyncReceiveAnalogClock(void) nonbanked {
    unsigned char gate = rSB;
    unsigned char steps = 0;

    if (!wSyncInGate && gate) {
        steps = wSyncInPulses + 1;
        if (wPlayMode) {
            wAnaInStepLen = (wAnaInPulseCount * 256u) / wSyncMode2;
            wSyncInPulses = wSyncMode2 - 1;
            wAnaInStepAccum = 0;
            if (!wAnaInPrevPlayMode)
                steps++;
        }
        wAnaInPulseCount = 0;
        wAnaInPrevPlayMode = wPlayMode;
    } else {
        if (wSyncInPulses) {
            wAnaInStepAccum += 256;
            if (wAnaInStepAccum >= wAnaInStepLen) {
                wAnaInStepAccum -= wAnaInStepLen;
                steps = 1;
                wSyncInPulses--;
            }
        }
        wAnaInPulseCount++;
    }
    wSyncInGate = gate;
    rSC = 0x81;
    while (steps--)
        SendByteStep();
}
