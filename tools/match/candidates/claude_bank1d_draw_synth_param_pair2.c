/* Bank $1D: DrawSynthParamPair2. */
extern unsigned char wSynthScreen;
extern void DrawHexByte(unsigned char value) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void DrawSynthParamPair2(unsigned char field) nonbanked {
    unsigned int address;
    unsigned char value;

    address = (unsigned int)0xbeb2 + ((unsigned int)wSynthScreen << 4);
    address = address + (unsigned int)field;
    value = ReadSongByte(1, address);
    if (value) {
        value--;
        DrawHexByte(value);
        WriteSongByte(1, address, value);
    }
}
