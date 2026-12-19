extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;
extern unsigned int SynthCalcParamAddr(unsigned char bit) nonbanked;

void SynthCopyParam(unsigned char bit) nonbanked {
    unsigned int address;
    unsigned char value;

    address = SynthCalcParamAddr(bit);
    value = ReadSongByte(1, address);
    bit &= 7;
    value &= ~(unsigned char)(1 << bit);
    WriteSongByte(1, address, value);
}
