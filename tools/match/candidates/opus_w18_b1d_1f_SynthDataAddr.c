extern unsigned char wSynthScreen;
extern unsigned char wSynthSignalType;
extern unsigned char wSynthWaveShape;
extern unsigned char wSynthFilterParam;
extern unsigned char wSynthFilterType;
extern unsigned char wSynthSegLen1;
extern unsigned char wSynthSegLen2;
extern unsigned char wSynthSegLen3;
extern unsigned char wSynthRenderIdx;
extern unsigned char wSynthRenderActive;
extern unsigned char wSynthCurveLen2[16];
extern unsigned char wSynthCurveCutoff[16];
extern unsigned char wSynthCurveLen1[16];
extern unsigned char wSynthCurveLen3[16];
extern unsigned char wSynthCurveWave[16];
extern unsigned char wSynthCurvePhase[16];
extern void SynthFillWaveRange(unsigned char start, unsigned char end,
                               unsigned char *curve) nonbanked;
extern unsigned char wSynthFilterCutoff;
extern unsigned int wSynthRenderDst;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

void SynthDataAddr(void) nonbanked {
    unsigned int address;
    unsigned char value;
    unsigned char start;
    unsigned char end;
    unsigned char *dest;

    address = (unsigned int)0xbeb2 + ((unsigned int)wSynthScreen << 4);
    wSynthSignalType = ReadSongByte(1, address++);
    wSynthWaveShape = ReadSongByte(1, address++);
    value = ReadSongByte(1, address++);
    SynthFillWaveRange(value >> 4, value & 0x0f, wSynthCurveWave);
    wSynthFilterParam = ReadSongByte(1, address++);
    wSynthFilterType = ReadSongByte(1, address++);
    wSynthSegLen3 = ReadSongByte(1, address++);
    wSynthSegLen1 = ReadSongByte(1, address++);
    wSynthFilterCutoff = ReadSongByte(1, address++) << 3;
    wSynthSegLen2 = ReadSongByte(1, address++);
    SynthFillWaveRange(wSynthSegLen3, ReadSongByte(1, address++),
                       wSynthCurveLen3);
    SynthFillWaveRange(wSynthSegLen1, ReadSongByte(1, address++),
                       wSynthCurveLen1);
    SynthFillWaveRange(wSynthFilterCutoff, ReadSongByte(1, address++) << 3,
                       wSynthCurveCutoff);
    SynthFillWaveRange(wSynthSegLen2, ReadSongByte(1, address++),
                       wSynthCurveLen2);
    start = ReadSongByte(1, address++);
    end = ReadSongByte(1, address);
    SynthFillWaveRange(start + 0x0f, end + 0x0f, wSynthCurvePhase);
    dest = (unsigned char *)0xa000 + ((unsigned int)wSynthScreen << 8);
    wSynthRenderDst = (unsigned int)dest;
    wSynthRenderIdx = 0;
    wSynthRenderActive = 1;
}
