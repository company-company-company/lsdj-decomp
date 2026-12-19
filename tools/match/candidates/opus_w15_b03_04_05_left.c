/* Decrement the cursor note, wrapping at the channel limit. */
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
extern void DrawChainCellFar(unsigned char row) nonbanked;

void PhraseEditLeft(unsigned char row) nonbanked {
    unsigned int address = (unsigned int)(unsigned char *)((unsigned int)0xa000 + row);
    unsigned char redraw = 0;
    unsigned char note;

    if (wPhrase == 0xff)
        DebugTrap();
    if (row >= 16)
        DebugTrap();
    address += (unsigned int)wPhrase << 4;
    note = ReadSongByte(0, (unsigned char *)address);
    if (note == 0) {
        if (wCursorMode == 4)
            return;
        note = wDefaultNotes_p3[wSongCol];
        redraw = PhraseInstrEntered();
    } else {
        if (note == 1 && wCursorMode != 4 && wSongCol != 3)
            return;
        --note;
    }
    if (!note || note > PhraseModeTile())
        note = PhraseModeTile();
    PhraseResolveCursorNote(note);
    WriteSongByte(0, (unsigned char *)address, note);
    if (redraw)
        DrawPhraseScreen();
    else
        DrawChainCellFar(note);
}
