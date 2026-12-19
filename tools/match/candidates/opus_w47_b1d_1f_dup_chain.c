extern volatile unsigned char rRAMB, rRAMG;
extern void disable_interrupts(void) nonbanked;

/* All exits leave SRAM enabled and interrupts disabled, as in the ROM. */
unsigned char FindDupChain(unsigned char chain, unsigned char other) nonbanked {
    unsigned char *left, *right;
    unsigned int first = chain, second = other;
    unsigned char i;

    disable_interrupts();
    rRAMG = 0x0a;
    first <<= 4;
    second <<= 4;

    /* Phrase IDs */
    left = (unsigned char *)((unsigned int)0xa080 + first);
    right = (unsigned char *)((unsigned int)0xa080 + second);
    rRAMB = 1;
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* Transpose values */
    left = (unsigned char *)((unsigned int)0xa880 + first);
    right = (unsigned char *)((unsigned int)0xa880 + second);
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }
    return 1;
}
