extern volatile unsigned char rRAMB, rRAMG;
extern void disable_interrupts(void) nonbanked;

/* All exits leave SRAM enabled and interrupts disabled, as in the ROM. */
unsigned char FindDupTable(unsigned char table, unsigned char other) nonbanked {
    unsigned char *left, *right;
    unsigned int first = table, second = other;
    unsigned char i;

    first <<= 4;
    second <<= 4;
    disable_interrupts();
    rRAMG = 0x0a;

    /* First command */
    rRAMB = 1;
    left = (unsigned char *)((unsigned int)0xb680 + first);
    right = (unsigned char *)((unsigned int)0xb680 + second);
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* First value */
    left = (unsigned char *)((unsigned int)0xb880 + first);
    right = (unsigned char *)((unsigned int)0xb880 + second);
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* Second command */
    left = (unsigned char *)((unsigned int)0xba80 + first);
    right = (unsigned char *)((unsigned int)0xba80 + second);
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* Second value */
    left = (unsigned char *)((unsigned int)0xbc80 + first);
    right = (unsigned char *)((unsigned int)0xbc80 + second);
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* Envelope */
    left = (unsigned char *)((unsigned int)0xb690 + first);
    right = (unsigned char *)((unsigned int)0xb690 + second);
    rRAMB = 0;
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }

    /* Transpose */
    left = (unsigned char *)((unsigned int)0xb480 + first);
    right = (unsigned char *)((unsigned int)0xb480 + second);
    rRAMB = 1;
    for (i = 0; i < 16; ++i) {
        if (*left++ != *right++) return 0;
    }
    return 1;
}
