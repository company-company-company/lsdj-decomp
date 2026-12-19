extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;
extern unsigned char KitIndexToBank(unsigned char kit) nonbanked;

unsigned char KitExists(unsigned char kit) nonbanked {
    unsigned char saved = hCurrentBank;
    unsigned char bank = KitIndexToBank(kit);
    unsigned char result;

    if (bank > 0x3f)
        return 0;
    romBank = hCurrentBank = bank;
    result = *(unsigned int *)0x4000 == 0x4060;
    romBank = hCurrentBank = saved;
    return result;
}
