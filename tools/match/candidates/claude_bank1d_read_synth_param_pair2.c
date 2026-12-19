/* Bank $1D: ReadSynthParamPair2. */
extern unsigned char wSynthScreen;
extern void DrawHexByte(unsigned char value) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void ReadSynthParamPair2(unsigned char field, unsigned char step) nonbanked {
    unsigned int address;
    unsigned int value;

    address = (unsigned int)0xbeb2 + ((unsigned int)wSynthScreen << 4);
    address = address + (unsigned int)field;
    value = ReadSongByte(1, address);
    value = value - (unsigned int)step;
    if (value & 0x8000) value = 0;
    DrawHexByte(value);
    WriteSongByte(1, address, value);
}
