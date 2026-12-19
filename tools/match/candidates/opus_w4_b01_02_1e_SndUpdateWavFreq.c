extern unsigned char wSndUpdateFlags, wChanCmdStep[];
extern unsigned int wChanFreq[], wChanPitchCur[];
extern sfr unsigned char hSoundCh;
extern sfr unsigned char hFxValue;
extern unsigned int MulU16(unsigned int a, unsigned int b) nonbanked;

void SndUpdateWavFreq(void) nonbanked {
    if (wSndUpdateFlags && hSoundCh == 2) {
        wChanFreq[hSoundCh] += MulU16((int)(signed char)hFxValue, 3);
    } else {
        wChanPitchCur[hSoundCh] += (unsigned int)(int)(signed char)hFxValue << 3;
        wChanCmdStep[hSoundCh] = 1;
    }
}
