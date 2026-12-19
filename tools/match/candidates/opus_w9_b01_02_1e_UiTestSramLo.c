extern volatile unsigned char rRAMG, rRAMB;
extern void SeedRandom16(unsigned int seed) nonbanked;
extern unsigned char Random16(void) nonbanked;

unsigned char UiTestSramLo(void) nonbanked {
    unsigned char bank;
    unsigned char *p;
    SeedRandom16(0x1234);
    rRAMG = 0x0a;
    for (bank = 0; bank < 4; ++bank) {
        p = (unsigned char *)0xa000;
        rRAMB = bank;
        while (p != (unsigned char *)0xc000) {
            *p = Random16();
            ++p;
        }
    }
    SeedRandom16(0x1234);
    for (bank = 0; bank < 4; ++bank) {
        p = (unsigned char *)0xa000;
        rRAMB = bank;
        while (p != (unsigned char *)0xc000) {
            if (*p != Random16())
                return 0;
            ++p;
        }
    }
    rRAMG = 0;
    return 1;
}
