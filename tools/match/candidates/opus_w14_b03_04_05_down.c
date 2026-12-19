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

/* Move down one octave, using smaller steps on the noise channel. */
void PhraseEditDown(unsigned char row) nonbanked {
    unsigned int address = (unsigned int)(unsigned char *)((unsigned int)0xa000 + row);
    unsigned char step = 12;
    unsigned char redraw = 0;
    unsigned char note;
    unsigned char noise;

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
        noise = wSongCol == 3;
        if (noise) {
            switch ((unsigned char)(note > 60 ? note - 60 : note)) {
            case 3: case 57: case 63:
                step = 3;
                break;
            case 2: case 58: case 62:
                step = 2;
                break;
            case 1: case 59: case 60: case 61:
                step = 1;
                break;
            default:
                step = 4;
            }
        }
        note -= step;
        if (wCursorMode == 4 || noise) {
            while (note > PhraseModeTile() || !note)
                note += PhraseModeTile();
        } else {
            while (note > (unsigned char)-step || !note)
                note += step;
        }
    }
    PhraseResolveCursorNote(note);
    WriteSongByte(0, (unsigned char *)address, note);
    if (redraw)
        DrawPhraseScreen();
    else
        DrawChainCellFar(note);
}
