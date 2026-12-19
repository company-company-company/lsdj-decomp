extern unsigned char wSynthWaveScratch[];
extern unsigned char wSynthRenderIdx;
extern unsigned char wSynthCurvePhase[];
extern unsigned int wSynthWaveSamples[];
extern unsigned char wSynthSegLen3;
extern unsigned char wSynthSegLen2;
extern unsigned char wSynthFilterParam;

void SynthComposeWave(void) nonbanked {
    unsigned char *out;
    unsigned char i;
    unsigned int inset;
    int low, high;
    int sample;

    out = wSynthWaveScratch;
    inset = 16 - (unsigned int)wSynthCurvePhase[wSynthRenderIdx];
    low = (inset >> 1) << 4;
    high = 256 - (((inset + 1) >> 1) << 4);
    for (i = 0; i < 32; i++) {
        sample = wSynthWaveSamples[i];
        sample *= wSynthSegLen3;
        /* SDCC 2.2.1 shifts words logically. Restore the 12-bit sign. */
        sample >>= 4;
        if ((unsigned int)sample & 0x800) sample |= 0xf000UL;
        sample = (unsigned int)sample + 128;
        sample += wSynthSegLen2;
        switch (wSynthFilterParam) {
        case 0: /* Clip */
            if (sample < low) sample = low;
            else if (sample > high) sample = high;
            break;
        case 1: /* Fold */
            sample &= 0xfff0UL;
            if (high == low) sample = high;
            else for (;;) {
                if (sample >= high + 1) sample = 2 * high - sample;
                else if (sample < low) sample = 2 * low - sample;
                else break;
            }
            break;
        case 2: /* Wrap */
            sample &= 0xfff0UL;
            if (high == low) sample = high;
            else {
                while (sample > high) {
                    sample -= high + 16;
                    sample += low;
                }
                while (sample < low) {
                    sample += (unsigned int)high + 16u;
                    sample -= low;
                }
            }
            break;
        }
        *out++ = (unsigned int)sample >> 4;
    }
}
