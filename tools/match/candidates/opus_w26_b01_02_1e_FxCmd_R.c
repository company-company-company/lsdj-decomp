extern sfr unsigned char hFxValue, hSoundCh;
extern unsigned char wChanCmdRate[], wChanRetrigTimer[], wChanRetrigRate[];
extern unsigned char wFxChannel, wFxRetrigTimer[], wChanFxSlots[];
extern unsigned char wChanEnvVolOffset[], wFxSlotEnvTimer[];
extern unsigned char MulU8(unsigned char a, unsigned char b) nonbanked;
extern void SndResetPitchState(void) nonbanked;

void FxCmd_R(void) nonbanked {
    unsigned char channel, slot;
    unsigned char high = hFxValue & 0xf0;
    unsigned char ticks;
    if (high == 0x80) {
        ticks = hFxValue & 15;
        ticks = MulU8(ticks, wChanCmdRate[hSoundCh] + 1);
        channel = hSoundCh;
        wChanRetrigTimer[channel] = ++ticks;
        wChanRetrigRate[channel] = ticks & 15;
    } else {
        ticks = (hFxValue - 1) & 15;
        if (ticks != 15)
            ticks = MulU8(ticks, wChanCmdRate[hSoundCh] + 1);
        slot = wFxChannel;
        wFxRetrigTimer[slot] = ticks;
        wChanFxSlots[slot] = wChanFxSlots[wFxChannel] | 2;
        wChanEnvVolOffset[wFxChannel] = high;
        if (wFxChannel < 4)
            wFxSlotEnvTimer[wFxChannel] = 0;
        else
            SndResetPitchState();
    }
}
