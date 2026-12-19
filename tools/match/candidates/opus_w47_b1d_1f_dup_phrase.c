extern volatile unsigned char rRAMB, rRAMG;
extern void disable_interrupts(void) nonbanked;

/* All exits leave SRAM enabled and interrupts disabled, as in the ROM. */
unsigned char FindDupPhrase(unsigned char phrase, unsigned char other) nonbanked {
    unsigned char *left, *right;
    unsigned int first = phrase, second = other;
    unsigned char i;

    disable_interrupts();
    rRAMG = 0x0a;
    first <<= 4;
    second <<= 4;

    /* Notes */
    left = (unsigned char *)((unsigned int)0xa000 + first);
    right = (unsigned char *)((unsigned int)0xa000 + second);
    rRAMB = 0;
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* Instruments */
    rRAMB = 3;
    left = (unsigned char *)((unsigned int)0xb000 + first);
    right = (unsigned char *)((unsigned int)0xb000 + second);
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* Commands */
    rRAMB = 2;
    left = (unsigned char *)((unsigned int)0xa000 | first);
    right = (unsigned char *)((unsigned int)0xa000 | second);
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* Command values */
    left = (unsigned char *)((unsigned int)0xaff0 + first);
    right = (unsigned char *)((unsigned int)0xaff0 + second);
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }
    return 1;
}
