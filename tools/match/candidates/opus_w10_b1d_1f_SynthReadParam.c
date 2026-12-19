extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;
extern unsigned int SynthCalcParamAddr(unsigned char bit) nonbanked;

unsigned char SynthReadParam(unsigned char bit) nonbanked {
    unsigned char value = ReadSongByte(1, SynthCalcParamAddr(bit));
    return value & (unsigned char)((unsigned char)1 << (bit & 7));
}
