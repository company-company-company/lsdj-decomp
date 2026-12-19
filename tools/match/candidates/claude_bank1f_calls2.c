/* Bank $1F helpers that call routines from claude_bank1f_calls.c. */

extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;

extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern void DrawStringIndexed(unsigned char offset) nonbanked;
extern unsigned char GetInstrEnv1F(void) nonbanked;
extern unsigned char GetInstrByte1F9(void) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                  unsigned char field) nonbanked;
extern void InstrHSongAddr(unsigned char synth) nonbanked;
extern void InstrHScanChainRows(unsigned char chain) nonbanked;
extern unsigned char InstrHReadPhraseRef(unsigned char instrument) nonbanked;
extern void InstrHMarkInstrTable(unsigned char instrument) nonbanked;
extern unsigned char MarkPhraseDataUsed(unsigned char phrase) nonbanked;
extern unsigned char InstrHCountUsedTables(void) nonbanked;
extern unsigned char InstrHGetTableUsed(unsigned char table) nonbanked;
extern void ReadTableRowCmds(unsigned char table) nonbanked;

void InstrHScanInstrTables(void) nonbanked {
    unsigned char instrument;
    for (instrument = 0; instrument < 0x40; instrument++) {
        if (InstrHReadPhraseRef(instrument)) InstrHMarkInstrTable(instrument);
    }
}

unsigned char InstrHScanChainPhrases(unsigned char chain) nonbanked {
    unsigned char phrase = chain << 4;
    unsigned char i;
    for (i = 0; i != 0x10; i++) {
        if (MarkPhraseDataUsed(phrase)) return 1;
        phrase++;
    }
    return 0;
}

unsigned char InstrHProcessUsedTables(void) nonbanked {
    unsigned char before = InstrHCountUsedTables();
    unsigned char table;
    for (table = 0; table < 0x20; table++) {
        if (InstrHGetTableUsed(table)) ReadTableRowCmds(table);
    }
    return !(before == InstrHCountUsedTables());
}

void GetInstrEnv1F2(void) nonbanked {
    unsigned char value;
    wVramCursor = 0x98a7;
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawString("/--/--");
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    wVramCursor = 0x98a5;
    DrawHexByte(ReadCurInstrByte(1));
    if (!GetInstrEnv1F()) return;
    wVramCursor = 0x98a8;
    DrawHexByte(ReadCurInstrByte(9));
    if (!GetInstrByte1F9()) return;
    value = ReadCurInstrByte(10);
    wVramCursor = 0x98ab;
    if (value & 0xf0) {
        DrawHexByte(value);
    } else {
        DrawByte(value >> 4);
        DrawStringIndexed(0x2d);
    }
}

