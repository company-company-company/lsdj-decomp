extern unsigned char ReadInstrByte(unsigned char instrument,
                                  unsigned char field) nonbanked;
extern void InstrHSongAddr(unsigned char synth) nonbanked;
extern void InstrHScanChainRows(unsigned char chain) nonbanked;

void InstrHScanTableRows(void) nonbanked {
    unsigned char i;
    unsigned char used[0x10];
    unsigned char instrument;
    i = 0x10;
    do {
        used[i - 1] = 0;
    } while ((i = i - 1) != 0);
    for (instrument = 0; instrument < 0x40; instrument++) {
        if ((ReadInstrByte(instrument, 0) & 3) == 1) {
            used[ReadInstrByte(instrument, 3) >> 4] = 1;
        }
    }
    for (i = 0; i < 0x10; i++) {
        if (!used[i]) {
            InstrHSongAddr(i);
            InstrHScanChainRows(i);
        }
    }
}
