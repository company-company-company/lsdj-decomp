extern unsigned char wPhrase;
extern unsigned char wPhraseRow;
extern char wStrBuffer[];
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern void FarCallArg3(unsigned char bank, unsigned int address, unsigned char first,
                        unsigned char second, unsigned char third) nonbanked;
extern void strcpy(char *dst, const char *src) nonbanked;
extern unsigned char ClaimInstrSlot(unsigned char instrument) nonbanked;
extern void WritePhraseInstrument(unsigned char phrase, unsigned char row,
                                  unsigned char instrument) nonbanked;
extern void DrawMessageBar(void) nonbanked;

unsigned char AllocNextFreeInstr(void) nonbanked {
    unsigned char instrument;
    for (instrument = 0; instrument < 0x40; instrument++) {
        if (ClaimInstrSlot(instrument)) {
            FarCallArg3(4, (unsigned int)WritePhraseInstrument, wPhrase, wPhraseRow,
                        instrument);
            return instrument;
        }
    }
    strcpy(wStrBuffer, "OUT OF MEMORY. CLEAN INSTR DATA IN PROJECT SCREEN");
    FarCallPointer(1, DrawMessageBar);
    return 0xff;
}
