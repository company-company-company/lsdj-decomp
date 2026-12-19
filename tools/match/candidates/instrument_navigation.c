/* Previous/next occupied-instrument selection. The inherited names describe
 * screen operations, but the loops search the bank-1 instrument-use map. */
extern unsigned char Instrument;
extern unsigned int MsgStrPtr;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawInstrumentScreen(void) nonbanked;
extern void UiDrawTextHw(void);

void InstrScreenRefresh(void) nonbanked {
    MsgStrPtr = 0;
    if (Instrument) {
        while (Instrument && !ReadSongByte(1, (unsigned int)0xa040 + --Instrument)) {}
        FarCall(1, (unsigned int)UiDrawTextHw);
        DrawInstrumentScreen();
    }
}

void InstrAdjustNumber(void) nonbanked {
    if (Instrument) {
        Instrument -= 16;
        if (Instrument > 0x40) Instrument = 0;
        ++Instrument;
        InstrScreenRefresh();
    }
}

void InstrScreenEnter(void) nonbanked {
    MsgStrPtr = 0;
    while (Instrument != 0x40 && !ReadSongByte(1, (unsigned int)0xa040 + ++Instrument)) {}
    FarCall(1, (unsigned int)UiDrawTextHw);
    DrawInstrumentScreen();
}
