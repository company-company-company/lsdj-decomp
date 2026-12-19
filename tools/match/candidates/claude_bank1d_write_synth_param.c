/* Bank $1D: WriteSynthParam. */
extern unsigned char wSynthScreen;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void WriteSynthParam(unsigned char field, unsigned char value) nonbanked {
    unsigned int address;

    address = (unsigned int)0xbeb2 + ((unsigned int)wSynthScreen << 4);
    address = address + (unsigned int)field;
    WriteSongByte(1, address, value);
}
