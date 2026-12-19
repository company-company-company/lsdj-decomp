/* RenderSynthWave handles signal 3 in SRAM. Signals 0 through 2 select
 * waveform blocks in bank 1E.
 */
extern unsigned char WaveBlocksF[];
extern unsigned char WaveBlocksE[];
extern unsigned char WaveBlocksD[];
extern unsigned char WaveBlocksC[];
extern unsigned char WaveBlocksB[];
extern unsigned char WaveBlocksA[];
extern unsigned char wSynthRenderIdx;
extern unsigned char wSynthCurveWave[];
extern unsigned char wSynthWaveShape;
extern unsigned char wSynthSignalType;
extern unsigned char wSynthSegLen1;
extern unsigned int wSynthMix[];
extern void LoadBank1EBlock(unsigned char *block) nonbanked;
extern void SynthRenderWaveA(unsigned char level) nonbanked;
extern void SynthRenderWaveB(unsigned char level) nonbanked;

void SynthRenderWaveType(void) nonbanked {
    unsigned char level = wSynthCurveWave[wSynthRenderIdx];
    unsigned char i;
    unsigned int offset;

    switch (wSynthWaveShape) {
    case 0:
        switch (wSynthSignalType) {
        default:
            offset = wSynthSegLen1 & 0xf0;
            offset = (unsigned int)(WaveBlocksA + (offset << 1));
            break;
        case 1:
            offset = wSynthSegLen1 & 0xe0;
            offset >>= 1;
            offset = (unsigned int)(WaveBlocksB + (offset << 1));
            break;
        case 2:
            offset = wSynthSegLen1 & 0xe0;
            offset >>= 1;
            offset = (unsigned int)(WaveBlocksC + (offset << 1));
            break;
        }
        LoadBank1EBlock((unsigned char *)offset);
        SynthRenderWaveA(level + 1);
        if (level) SynthRenderWaveB(level);
        break;
    case 1:
        switch (wSynthSignalType) {
        case 0:
            offset = wSynthSegLen1 & 0xf0;
            offset = (unsigned int)(WaveBlocksD + (offset << 1));
            break;
        case 1:
            offset = wSynthSegLen1 & 0xe0;
            offset >>= 1;
            offset = (unsigned int)(WaveBlocksE + (offset << 1));
            break;
        case 2:
            offset = wSynthSegLen1 & 0xe0;
            offset >>= 1;
            offset = (unsigned int)(WaveBlocksF + (offset << 1));
            break;
        }
        LoadBank1EBlock((unsigned char *)offset);
        SynthRenderWaveB(level + 1);
        if (level) SynthRenderWaveA(level);
        break;
    case 2:
        i = 32;
        do {
            wSynthMix[i - 1] = 0;
            --i;
        } while (i);
        SynthRenderWaveA(level ? level : 1);
        SynthRenderWaveB(level ? level : 1);
        break;
    case 3:
        switch (wSynthSignalType) {
        case 0: offset = (unsigned int)&WaveBlocksA[0xf0]; break;
        case 1: offset = (unsigned int)&WaveBlocksB[0x70]; break;
        case 2: offset = (unsigned int)&WaveBlocksC[0x70]; break;
        }
        LoadBank1EBlock((unsigned char *)offset);
        SynthRenderWaveA(level);
        SynthRenderWaveB(level);
        break;
    }
}
