extern unsigned char wPhrase;
extern unsigned char wCursorMode;
extern unsigned char wSongCol;
extern unsigned char wDefaultNotes_p3[];
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address,
                          unsigned char value) nonbanked;
extern void PhraseResolveCursorNote(unsigned char value) nonbanked;

extern unsigned char PhraseInstrEntered(void) nonbanked;
extern unsigned char PhraseModeTile(void) nonbanked;
extern void DrawPhraseScreen(void) nonbanked;
extern void DrawChainCellFar(unsigned char note) nonbanked;

void PhraseEditRight(unsigned char row) nonbanked {
    unsigned int address = (unsigned int)(unsigned char *)((unsigned int)0xa000 + row);
    unsigned char redraw = 0;
    unsigned char note;
    unsigned char *cell;

    if (wPhrase == 0xff)
        DebugTrap();
    if (row >= 16)
        DebugTrap();
    address += (unsigned int)wPhrase << 4;
    cell = (unsigned char *)address;
    note = ReadSongByte(0, cell);
    if (!note) {
        if (wCursorMode == 4)
            return;
        row = wDefaultNotes_p3[wSongCol];
        redraw = PhraseInstrEntered();
    } else {
        if (note == PhraseModeTile() && wCursorMode != 4 && wSongCol != 3)
            return;
        row = note + 1;
    }
    if (row > PhraseModeTile() || !row)
        row = 1;
    PhraseResolveCursorNote(row);
    WriteSongByte(0, cell, row);
    if (redraw)
        DrawPhraseScreen();
    else
        DrawChainCellFar(row);
}
