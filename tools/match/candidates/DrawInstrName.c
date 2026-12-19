extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
extern unsigned char wPhrase;
extern unsigned char wSongCol;
extern unsigned char wNameEditBuf[5];
extern unsigned char wSampleNoteString[6];
extern unsigned char wSelectDigitPal;
extern unsigned char wSelectPal;
extern unsigned char wPhraseInstrCache[1];
extern unsigned char wInstrRemapDirty;
extern unsigned char wInstrRemapTable[16];
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int function,
                       unsigned char value) nonbanked;
extern void PhraseDrawCursorGlyph(unsigned char row) nonbanked;
extern void SetColInstrument(unsigned char instrument) nonbanked;
extern void WritePhraseInstrument(unsigned char phrase, unsigned char row,
                                  unsigned char instrument) nonbanked;
extern void WritePhraseNote(unsigned char row, unsigned char value) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void PrelistenCursorRow(void) nonbanked;
extern void CopyInstrName(void);
extern void ClearMessageBar(void);

unsigned char DrawInstrName(unsigned char row, unsigned char instrument) nonbanked {
    unsigned char i;
    unsigned char wrote = 0;

    FarCallArg(1, (unsigned int)CopyInstrName, instrument);
    for (i = 0; i < 5; i++)
        wSampleNoteString[i] = wNameEditBuf[i] ? wNameEditBuf[i] : ' ';
    wSampleNoteString[5] = ' ';
    FarCall(1, (unsigned int)ClearMessageBar);
    PhraseDrawCursorGlyph(row);
    SetColInstrument(instrument);
    WritePhraseInstrument(wPhrase, row, instrument);
    BgDigitPalette = wSelectDigitPal;
    BgPalette = wSelectPal;
    DrawHexByte(instrument);
    if (wSongCol == 3 && instrument < 0x40 && ReadInstrByte(instrument, 0) == 3) {
        WritePhraseNote(row, wPhraseInstrCache[0] = ReadInstrByte(instrument, 4));
        wrote = 1;
    }
    PrelistenCursorRow();
    wInstrRemapDirty = 1;
    wInstrRemapTable[row] = instrument;
    return wrote;
}
