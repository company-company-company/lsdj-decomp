extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;

unsigned char FarCallArg2(unsigned char bank,
        unsigned char (*fn)(unsigned char, unsigned char) nonbanked,
        unsigned char x, unsigned char y) nonbanked {
    unsigned char saved = hCurrentBank;
    unsigned char result;

    romBank = hCurrentBank = bank;
    result = (*fn)(x, y);
    romBank = hCurrentBank = saved;
    return result;
}
