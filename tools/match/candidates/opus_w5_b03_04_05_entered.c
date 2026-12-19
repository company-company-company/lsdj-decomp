extern unsigned char wSongCol;
extern unsigned char wColInstrument[];
extern unsigned char wDrawStep;
extern unsigned char wPhrase;
extern char wPhraseRow;
extern unsigned char wPhraseCol;
extern unsigned char wSampleNoteString[];
extern unsigned char wNameEditBuf[];
extern unsigned char PhraseReadCmdValCursor(void) nonbanked;
extern void SetColInstrument(unsigned char instrument) nonbanked;
extern unsigned char AllocNextFreeInstr(void);
extern void CopyInstrName(unsigned char instrument);
extern void ClearMessageBar(void);
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address, unsigned char arg) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void WritePhraseInstrument(unsigned char phrase, unsigned char row, unsigned char instrument) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument, unsigned char field) nonbanked;
extern void WritePhraseNote(unsigned char row, unsigned char note) nonbanked;
extern void PhraseDrawCursorGlyph(unsigned char row) nonbanked;

unsigned char PhraseInstrEntered(void) nonbanked {
    unsigned char instrument = PhraseReadCmdValCursor();
    unsigned char redraw = 0;
    unsigned char note, i;
    if (instrument > 0x40) {
        if (wColInstrument[wSongCol] == 0xff) {
            SetColInstrument(FarCallByte(0x1f, (unsigned int)AllocNextFreeInstr));
            ++wDrawStep;
        }
        WritePhraseInstrument(wPhrase, wPhraseRow, wColInstrument[wSongCol]);
        if (wSongCol == 3 && wColInstrument[3] < 0x40) {
            note = ReadInstrByte(wColInstrument[3], 4);
            if (note > 120)
                note = 120;
            WritePhraseNote(wPhraseRow, note);
        }
        redraw = 1;
    } else {
        SetColInstrument(instrument);
        if (wPhraseCol == 2) {
            FarCallArg(1, (unsigned int)CopyInstrName, instrument);
            for (i = 0; i < 5; ++i)
                wSampleNoteString[i] = wNameEditBuf[i] ? wNameEditBuf[i] : ' ';
            wSampleNoteString[5] = ' ';
            FarCall(1, (unsigned int)ClearMessageBar);
            PhraseDrawCursorGlyph(wPhraseRow);
        }
    }
    return redraw;
}
