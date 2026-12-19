extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;

void FarCallArg3(unsigned char bank, void (*fn)(unsigned char, unsigned char, unsigned char) nonbanked,
                 unsigned char x, unsigned char y, unsigned char z) nonbanked {
    unsigned char saved = hCurrentBank;

    romBank = hCurrentBank = bank;
    (*fn)(x, y, z);
    romBank = hCurrentBank = saved;
}
