/* Bank $1F: instrument-editor helpers, song CLEAN de-dupe helpers and
 * phrase-screen update routines. */

extern unsigned char wSpeechCursorRow;
extern unsigned char wPhraseCol;
extern unsigned char wPhraseRow;

extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern unsigned char FarCallArgByte(unsigned char bank, unsigned int address,
                                    unsigned char value) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void RedrawScreen(void) nonbanked;
extern unsigned char IsPhraseUsed(unsigned char phrase) nonbanked;
extern unsigned char IsChainUsed(unsigned char chain) nonbanked;
extern void DrawPhraseCellValue(unsigned char col, unsigned char row) nonbanked;
extern void InstrHReadCursorCell(unsigned char col, unsigned char row) nonbanked;

unsigned char InstrHGetParamPlus4(void) nonbanked {
    unsigned int field = wSpeechCursorRow;
    field += 4;
    return field;
}

void RedrawScreenFar1F(void) nonbanked {
    FarCall(4, (unsigned int)RedrawScreen);
}

unsigned char GetInstrEnv1F(void) nonbanked {
    return ReadCurInstrByte(1) & 0x0f;
}

void DrawPhraseCursor(void) nonbanked {
    unsigned char row = wPhraseRow;
    unsigned char col = wPhraseCol;
    DrawPhraseCellValue(col, row);
}

void InstrHReadCursorCellAt(void) nonbanked {
    unsigned char row = wPhraseRow;
    unsigned char col = wPhraseCol;
    InstrHReadCursorCell(col, row);
}

unsigned char InstrHReadPhraseRef(unsigned char instrument) nonbanked {
    return ReadSongByte(1, (unsigned int)0xa040 + instrument);
}

extern unsigned char wSampleNoteString[];
extern void ReadKitName(unsigned char kit) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;

void DrawKitNameCell(unsigned char kit) nonbanked {
    ReadKitName(kit);
    DrawHexByte(kit + 1);
    DrawStringTile20();
    DrawString(wSampleNoteString);
}

extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

extern unsigned char wSongReadBuf[];
extern void ReadSongBytes(unsigned char bank, unsigned int address,
                          unsigned char *destination) nonbanked;

unsigned char InstrHReadTableRow(unsigned char bank, unsigned int address) nonbanked {
    ReadSongBytes(bank, address, wSongReadBuf);
    for (bank = 0; bank != 0x10; bank++) {
        if (wSongReadBuf[bank]) return 0;
    }
    return 1;
}

extern unsigned char FarCallArg2(unsigned char bank, unsigned int address,
                                 unsigned char first, unsigned char second) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address,
                       unsigned char value) nonbanked;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern void MarkPhraseUsed(unsigned char phrase) nonbanked;

extern unsigned char wLiveStartCol;
extern unsigned char wPlayMode;
extern unsigned char wSongCol;
extern unsigned char wPhrase;
extern unsigned char wChanPhrase[4];
extern unsigned char wChanPhraseRow[4];
extern const unsigned char DefaultWaveFrameB1F[0x10];
extern void SetSpriteY(unsigned char sprite, unsigned char row) nonbanked;
extern void ClearSpriteY(unsigned char sprite) nonbanked;
extern void DebugTrap(void) nonbanked;

void WriteChainPhrase(unsigned char chain, unsigned char row,
                      unsigned char phrase) nonbanked {
    unsigned char *chainRows;
    if (chain & 0x80) DebugTrap();
    if (row >= 0x10) DebugTrap();
    chainRows = (unsigned char *)0xa080 + ((unsigned int)chain << 4);
    WriteSongByte(1, (unsigned int)(chainRows + row), phrase);
}

unsigned char MarkPhraseDataUsed(unsigned char phrase) nonbanked {
    unsigned char *address = (unsigned char *)0xa000 + ((unsigned int)phrase << 4);
    unsigned char i;
    for (i = 0; i < 0x10; i++) {
        if (ReadSongByte(3, (unsigned int)address) != DefaultWaveFrameB1F[i]) return 1;
        address++;
    }
    return 0;
}

extern void DrawStringIndexed(unsigned char offset) nonbanked;
extern void InstrHMarkTableUsed(unsigned char table) nonbanked;

void DrawWordRow(unsigned char word) nonbanked {
    unsigned char index = word;
    index--;
    if (index < 0x0e) {
        unsigned int address = (unsigned int)0xbdd0 + (unsigned int)index * 3;
        unsigned char i;
        for (i = 0; i < 3; i++) {
            unsigned char ch = ReadSongByte(0, address++);
            if (!ch) ch = 0x20;
            DrawStringIndexed(ch);
        }
    } else {
        DrawString("---");
    }
}
void ClearTableRow(unsigned char bank, unsigned char *address) nonbanked {
    unsigned char i;
    for (i = 0; i < 0x10; i++) {
        WriteSongByte(bank, (unsigned int)address, 0);
        ++address;
    }
}

extern unsigned int wVramCursor;

