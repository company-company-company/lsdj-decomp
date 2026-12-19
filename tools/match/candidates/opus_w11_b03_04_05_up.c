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

void PhraseEditUp(unsigned char row) nonbanked {
    unsigned int address = (unsigned int)(unsigned char *)((unsigned int)0xa000 + row);
    unsigned char step = 12;
    unsigned char redraw = 0;
    unsigned char note;

    if (wPhrase == 0xff)
        DebugTrap();
    if (row >= 16)
        DebugTrap();
    address += (unsigned int)wPhrase << 4;
    note = ReadSongByte(0, (unsigned char *)address);
    /* Noise pitches use smaller steps near the octave boundaries. */
    if (wSongCol == 3) {
        switch (note) {
        case 58: case 59: case 118: case 119: case 120:
            step = 1;
            break;
        case 56: case 57: case 116: case 117:
            step = 2;
            break;
        case 54: case 55: case 114: case 115:
            step = 3;
            break;
        default:
            step = 4;
        }
    }
    if (!note) {
        if (wCursorMode == 4)
            return;
        note = wDefaultNotes_p3[wSongCol];
        redraw = PhraseInstrEntered();
    } else {
        note += step;
        if (wCursorMode == 4 || wSongCol == 3) {
            while (note > PhraseModeTile() || !note)
                note -= PhraseModeTile();
        } else {
            while (note > PhraseModeTile() || note < step)
                note -= step;
        }
    }
    PhraseResolveCursorNote(note);
    WriteSongByte(0, (unsigned char *)address, note);
    if (redraw)
        DrawPhraseScreen();
    else
        DrawChainCellFar(note);
}
