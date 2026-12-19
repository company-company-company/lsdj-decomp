extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;

void FarCallArg2V(unsigned char bank, void (*fn)(unsigned char, unsigned char) nonbanked,
                 unsigned char x, unsigned char y) nonbanked {
    unsigned char saved = hCurrentBank;

    romBank = hCurrentBank = bank;
    (*fn)(x, y);
    romBank = hCurrentBank = saved;
}
