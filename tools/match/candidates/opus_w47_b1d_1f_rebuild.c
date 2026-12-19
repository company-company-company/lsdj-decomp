extern volatile unsigned char rRAMB, rRAMG;
extern void disable_interrupts(void) nonbanked;
extern void enable_interrupts(void) nonbanked;
extern void MemSet(void *dst, unsigned char value, unsigned int length) nonbanked;
extern void InstrHScanUsedChains(void) nonbanked;
extern unsigned char IsPhraseUsedFar(unsigned char phrase) nonbanked;

void RebuildPhraseAllocMap(void) nonbanked {
    unsigned char phrase;
    unsigned int address;

    rRAMB = 1;
    disable_interrupts();
    rRAMG = 0x0a;
    MemSet((void *)0xbe82, 0, 32);
    rRAMG = 0;
    enable_interrupts();

    InstrHScanUsedChains();
    for (phrase = 0; phrase < 0xff; ++phrase) {
        if (!IsPhraseUsedFar(phrase)) {
            address = phrase;
            address <<= 4;
            address |= 0xa000;
            disable_interrupts();
            rRAMG = 0x0a;
            rRAMB = 0;
            MemSet((void *)address, 0, 16);
            rRAMB = 2;
            MemSet((void *)address, 0, 16);
            address += 0x0ff0;
            MemSet((void *)address, 0, 16);
            address += 16;
            rRAMB = 3;
            MemSet((void *)address, 0xff, 16);
            rRAMG = 0;
            enable_interrupts();
        }
    }
}
