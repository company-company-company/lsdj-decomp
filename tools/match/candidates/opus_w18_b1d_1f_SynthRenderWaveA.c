extern unsigned char wSynthSegLen1;
extern unsigned char wSynthSignalType;
extern signed char SineTable[];
extern signed char SynthShapeTableB[];
extern unsigned int wSynthWaveSamples[];

void SynthRenderWaveA(unsigned char level) nonbanked {
    unsigned char weight;
    unsigned char i;
    signed char *wave;
    unsigned int sample;

    weight = wSynthSegLen1 >> 4;
    if (wSynthSignalType == 2) wave = SynthShapeTableB;
    else wave = SineTable;
    if (wSynthSignalType) {
        weight &= 14;
        if (wSynthSignalType == 2) {
            weight >>= 1;
            if (weight > 4) weight = 4;
        }
    }
    for (i = 0; i < weight; i++) wave += 32;
    if (wSynthSignalType) {
        weight = wSynthSegLen1 & 31;
        weight >>= 1;
    } else weight = wSynthSegLen1 & 15;
    if (weight) {
        weight *= level;
        for (i = 0; i < 32; i++) {
            sample = (int)*wave;
            sample *= weight;
            if ((int)sample < 0) {
                sample >>= 4;
                sample |= 0xf000;
            }
            else
                sample >>= 4;
            wSynthWaveSamples[i] += sample;
            wave++;
        }
    }
}
