extern volatile sfr unsigned char hFxValue;
extern unsigned char wTempo, wTempoMode;
extern void GetTempoTimerValue7(void);
extern void FarCall(unsigned char bank, unsigned int function) nonbanked;

void FxCmd_T(void) nonbanked {
    wTempo = hFxValue;
    wTempoMode = 0;
    FarCall(7, (unsigned int)GetTempoTimerValue7);
}
