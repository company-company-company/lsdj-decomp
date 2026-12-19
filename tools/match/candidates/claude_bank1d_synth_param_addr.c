/* Bank $1D: SynthParamAddr. */
extern unsigned char wSynthScreen;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char SynthParamAddr(unsigned char field) nonbanked {
    unsigned int address;

    address = (unsigned int)0xbeb2 + ((unsigned int)wSynthScreen << 4);
    address = address + (unsigned int)field;
    return ReadSongByte(1, address);
}
