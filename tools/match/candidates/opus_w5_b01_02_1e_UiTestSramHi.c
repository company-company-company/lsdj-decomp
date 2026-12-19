extern volatile unsigned char rRAMG, rRAMB;
extern unsigned char TestSram(void) nonbanked;

unsigned char UiTestSramHi(void) nonbanked {
    unsigned char bank;
    rRAMG = 0x0a;
    for (bank = 4; bank < 16; ++bank) {
        rRAMB = bank;
        if (TestSram())
            return 0;
    }
    rRAMG = 0;
    return 1;
}
