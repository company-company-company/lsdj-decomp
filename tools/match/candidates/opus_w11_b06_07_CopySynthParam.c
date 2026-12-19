/* Bank 06 synth-parameter flag update. */

extern unsigned char wSynth;

extern unsigned int ChainCalcParamAddr(unsigned char parameter) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void CopySynthParam(void) nonbanked {
    volatile unsigned char index;
    unsigned int address = ChainCalcParamAddr(wSynth >> 4);
    unsigned char flags = ReadSongByte(1, address);

    WriteSongByte(1, address, flags | (1 << ((index = wSynth >> 4) & 7)));
}
