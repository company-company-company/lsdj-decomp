extern unsigned char wInstrRemapDirty;
extern unsigned char wInstrRemapTable[0x10];
extern unsigned char ClaimInstrSlot(unsigned char instrument) nonbanked;

void InitRemapTable(void) nonbanked {
    unsigned char i;
    for (i = 0; i != 0x10; i++) {
        unsigned char *slot = &wInstrRemapTable[i];
        unsigned char instrument = *slot;
        if (instrument < 0x40) {
            *slot = 0xff;
            ClaimInstrSlot(instrument);
        }
    }
    wInstrRemapDirty = 0;
}
