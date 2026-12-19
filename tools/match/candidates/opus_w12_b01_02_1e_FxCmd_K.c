extern volatile sfr unsigned char hFxValue;
extern unsigned char wFxChannel, wFxSlotCmdTimer[], wChanFxSlots[];
extern void SndSetupWaveTrigger(void) nonbanked;

void FxCmd_K(void) nonbanked {
    if (hFxValue) {
        wFxSlotCmdTimer[wFxChannel] = hFxValue - (3 < wFxChannel);
        wChanFxSlots[wFxChannel] = wChanFxSlots[wFxChannel] | 1;
    } else {
        SndSetupWaveTrigger();
    }
}
