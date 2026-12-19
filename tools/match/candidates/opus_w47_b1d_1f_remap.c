extern volatile unsigned char rRAMB, rRAMG;
extern unsigned char wColPhrase[4];
extern void disable_interrupts(void) nonbanked;
extern void enable_interrupts(void) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address, unsigned char arg) nonbanked;
extern void FreePhrase(unsigned char phrase) nonbanked;

void RemapPhraseRefs(unsigned char from, unsigned char to) nonbanked {
    unsigned char *ref = (unsigned char *)0xa080;
    unsigned char col;

    disable_interrupts();
    rRAMG = 0x0a;
    rRAMB = 1;
    while (ref != (unsigned char *)0xa880) {
        if (from == *ref) *ref = to;
        ++ref;
    }
    rRAMG = 0;
    enable_interrupts();

    FarCallArg(1, (unsigned int)FreePhrase, from);
    col = 4;
    do {
        if (from == wColPhrase[col - 1]) wColPhrase[col - 1] = to;
    } while ((col = col - 1) != 0);
}
