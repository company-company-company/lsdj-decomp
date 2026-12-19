extern unsigned char wSynthFilterCutoff;
extern unsigned char wSynthFilterBuf[32];
extern unsigned char SynthWrapIndex32(unsigned char index) nonbanked;
extern void memcpy(void *dst, const void *src, unsigned int count) nonbanked;
extern unsigned char wSynthWaveScratch[];

void SynthFilterPass(void) nonbanked {
    unsigned char index;
    unsigned char step;
    unsigned char source;

    step = 0x20 - (wSynthFilterCutoff >> 3);
    for (index = 0; index < 0x20; index++) {
        source = ((unsigned int)0x10 + ((unsigned int)index << 5)) / step % 0x20;
        wSynthFilterBuf[SynthWrapIndex32(index)] =
            wSynthWaveScratch[SynthWrapIndex32(source)];
    }
    memcpy(wSynthWaveScratch, wSynthFilterBuf, 0x20);
}
