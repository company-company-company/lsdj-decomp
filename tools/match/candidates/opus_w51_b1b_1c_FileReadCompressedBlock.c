/* The default wave frame must fit in the song before comparing all 16 bytes. */
extern unsigned int wCompDst;
extern const unsigned char DefaultWaveFrameB1C[16];
extern unsigned char ReadWorkingSongByte(unsigned int address) nonbanked;

unsigned char FileReadCompressedBlock(void) nonbanked {
    unsigned char i;
    if (wCompDst > 0x7ff0u)
        return 0;
    for (i = 0; i < 16; i++) {
        if (ReadWorkingSongByte(wCompDst + i) != DefaultWaveFrameB1C[i])
            return 0;
    }
    return 1;
}
