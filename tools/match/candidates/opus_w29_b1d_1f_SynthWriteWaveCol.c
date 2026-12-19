extern unsigned char wWaveEditX;
extern unsigned int wSynthRenderDst;
extern unsigned char wSynthWaveScratch[];
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void SynthWriteWaveCol(void) nonbanked {
    unsigned char column;

    for (column = 0; column < 0x20; column += 2) {
        wWaveEditX = wSynthWaveScratch[column] << 4;
        wWaveEditX = 0xff ^ (unsigned int)(wSynthWaveScratch[column + 1] + wWaveEditX);
        WriteSongByte(3, wSynthRenderDst++, wWaveEditX);
    }
}
