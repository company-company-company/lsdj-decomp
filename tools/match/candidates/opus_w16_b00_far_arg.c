extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;

unsigned char FarCallArgByte(unsigned char bank,
        unsigned char (*fn)(unsigned char) nonbanked,
        unsigned char x) nonbanked {
    unsigned char saved = hCurrentBank;
    unsigned char result;

    romBank = hCurrentBank = bank;
    result = (*fn)(x);
    romBank = hCurrentBank = saved;
    return result;
}
