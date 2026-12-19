/* The historical label refers to the sequence table of chain IDs. */
extern volatile unsigned char rRAMB, rRAMG;
extern unsigned char wColChain[4];
extern void disable_interrupts(void) nonbanked;
extern void enable_interrupts(void) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address, unsigned char arg) nonbanked;
extern void FreeChain(unsigned char chain) nonbanked;

void RemapTableRefs(unsigned char from, unsigned char to) nonbanked {
    unsigned char *ref = (unsigned char *)0xb290;
    unsigned char col;

    disable_interrupts();
    rRAMG = 0x0a;
    rRAMB = 0;
    while (ref != (unsigned char *)0xb690) {
        if (from == *ref) *ref = to;
        ++ref;
    }
    rRAMG = 0;
    enable_interrupts();

    FarCallArg(1, (unsigned int)FreeChain, from);
    col = 4;
    do {
        if (from == wColChain[col - 1]) wColChain[col - 1] = to;
    } while ((col = col - 1) != 0);
}
