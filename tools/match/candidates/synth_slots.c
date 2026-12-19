/* Legacy names retained for the symbol map. These inspect synth wave pages,
 * not phrase notes: 16 slots, each a 256-byte page in SRAM bank 3. */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern unsigned char DefaultWaveFrameB3[];
extern char TxtOutOfSynths[];
extern char StrBuffer[];
extern char *StrCopy(char *destination, const char *source) nonbanked;
extern void FarCall(unsigned char bank, void (*function)(void)) nonbanked;
extern void DrawMessageBar(void) nonbanked;

unsigned char InstrReadPhraseNote(unsigned char slot) nonbanked {
    unsigned char *address = (unsigned char *)0xa000 + ((unsigned int)slot << 8);

    do {
        if (ReadSongByte(3, address) != DefaultWaveFrameB3[(unsigned char)address & 15]) {
            return 1;
        }
        ++address;
    } while ((unsigned char)address != 0);
    return 0;
}

unsigned char ShowOutOfSynths(void) nonbanked {
    unsigned char slot;

    for (slot = 0; slot < 16; ++slot) {
        if (!InstrReadPhraseNote(slot)) {
            return slot;
        }
    }
    StrCopy(StrBuffer, TxtOutOfSynths);
    FarCall(1, DrawMessageBar);
    return 0xff;
}
