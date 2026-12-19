extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;

unsigned char FarCallByte(unsigned char bank,
                          unsigned char (*fn)() nonbanked) nonbanked {
    unsigned char saved = hCurrentBank;
    unsigned char result;

    romBank = hCurrentBank = bank;
    result = (*fn)();
    romBank = hCurrentBank = saved;
    return result;
}
