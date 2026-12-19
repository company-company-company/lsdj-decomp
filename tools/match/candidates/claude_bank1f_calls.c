/* Bank $1F helpers that call other bank $1F routines (kept out of
 * claude_bank1f.c so in-bank callees resolve to their ROM addresses). */

extern unsigned char wSongCol;
extern unsigned char wSpeechCursorRow;
extern unsigned char hGameboyType;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned char wInstrRemapDirty;
extern unsigned char wInstrRemapTable[0x10];

extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                  unsigned char field) nonbanked;
extern unsigned char GetInstrEnv1F(void) nonbanked;
extern unsigned char CanEnterSongCol(unsigned char col) nonbanked;
extern void InstrHMarkTableUsed(unsigned char table) nonbanked;
extern unsigned char IsPhraseUsedFar(unsigned char phrase) nonbanked;
extern unsigned char IsChainUsedFar(unsigned char chain) nonbanked;
extern unsigned char InstrHReadPhraseRef(unsigned char instrument) nonbanked;
extern void ComparePhraseToWork(unsigned char phrase) nonbanked;
extern void MarkChainPhrasesUsed(unsigned char chain) nonbanked;
extern void DrawChanStatus(unsigned char channel) nonbanked;
extern void InstrHPhraseAddr(unsigned char row) nonbanked;
extern unsigned char InstrHGetParamPlus4(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;
extern unsigned char InstrHGetTableUsed(unsigned char table) nonbanked;
extern unsigned char InstrHScanChainPhrases(unsigned char chain) nonbanked;
extern void GetInstrFlags1F5(unsigned char mask, unsigned char field) nonbanked;
extern void DrawStringIndexed(unsigned char offset) nonbanked;
extern unsigned char ClaimInstrSlot(unsigned char instrument) nonbanked;
extern unsigned char IsTableFree(unsigned int table) nonbanked;
extern void ShowMessage(unsigned char *text) nonbanked;
extern void ClearTable(unsigned char table) nonbanked;

unsigned char GetInstrByte1F9(void) nonbanked {
    unsigned char env = GetInstrEnv1F();
    unsigned char gate = ReadCurInstrByte(9) & 0x0f;
    return env && gate;
}

void HasEnterableColRight(void) nonbanked {
    unsigned char col;
    for (col = wSongCol + 1; col < 4; col++) {
        if (CanEnterSongCol(col)) return;
    }
}

void HasEnterableColLeft(void) nonbanked {
    unsigned char col;
    for (col = wSongCol - 1; col < 4; col--) {
        if (CanEnterSongCol(col)) return;
    }
}

void InstrHMarkInstrTable(unsigned char instrument) nonbanked {
    unsigned char table = ReadInstrByte(instrument, 6);
    if (table & 0x20) {
        InstrHMarkTableUsed(table & 0x1f);
    }
}

void InstrHScanUsedPhrases(void) nonbanked {
    unsigned char phrase;
    for (phrase = 0; phrase < 0xff; phrase++) {
        if (IsPhraseUsedFar(phrase)) ComparePhraseToWork(phrase);
    }
}

void InstrHScanUsedChains(void) nonbanked {
    unsigned char chain;
    for (chain = 0; chain < 0x80; chain++) {
        if (IsChainUsedFar(chain)) MarkChainPhrasesUsed(chain);
    }
}

void DrawAllChanStatus(void) nonbanked {
    DrawChanStatus(0);
    DrawChanStatus(1);
    DrawChanStatus(2);
    DrawChanStatus(3);
}

void InstrHScanChainRows(unsigned char chain) nonbanked {
    unsigned char row = chain << 4;
    unsigned char i;
    for (i = 0; i < 16; i++) {
        InstrHPhraseAddr(row);
        row++;
    }
}

void InstrHDrawParamField(void) nonbanked {
    unsigned char palette = !(wSpeechCursorRow & 1);
    DrawTextField(0, InstrHGetParamPlus4(), 3, palette);
}

void DrawInstrParamField(void) nonbanked {
    unsigned char palette;
    if (hGameboyType) palette = 3;
    else palette = 2;
    DrawTextField(0, InstrHGetParamPlus4(), 3, palette);
}

unsigned char InstrHCountUsedTables(void) nonbanked {
    unsigned char count = 0;
    unsigned char table;
    for (table = 0; table < 0x20; table++) {
        if (InstrHGetTableUsed(table)) count++;
    }
    return count;
}

unsigned char InstrHCountUsedPhrases(void) nonbanked {
    unsigned char count = 0;
    unsigned char phrase;
    for (phrase = 0; phrase < 0xff; phrase++) {
        if (IsPhraseUsedFar(phrase)) count++;
    }
    return count;
}

unsigned char InstrHCountUsedChains(void) nonbanked {
    unsigned char count = 0;
    unsigned char chain;
    for (chain = 0; chain < 0x80; chain++) {
        if (IsChainUsedFar(chain)) count++;
    }
    return count;
}

unsigned char InstrHScanAllChainPhr(void) nonbanked {
    unsigned char count = 0;
    unsigned char chain;
    for (chain = 0; chain < 0x10; chain++) {
        if (InstrHScanChainPhrases(chain)) count++;
    }
    return count;
}

void DrawTableFlag(void) nonbanked {
    GetInstrFlags1F5(0x40, 2);
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawStringIndexed(0x2f);
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    GetInstrFlags1F5(0x20, 9);
}

unsigned char FindFreeTable(void) nonbanked {
    unsigned char table;
    for (table = 0; table != 0x20; table++) {
        if (IsTableFree(table)) return table;
    }
    ShowMessage("OUT OF TABLES!");
    return 0xff;
}

unsigned char InstrHCollectUsedTables(void) nonbanked {
    unsigned char count = 0;
    unsigned char table;
    for (table = 0; table < 0x20; table++) {
        if (!InstrHGetTableUsed(table)) {
            if (!IsTableFree(table)) count++;
            ClearTable(table);
        }
    }
    return count;
}
