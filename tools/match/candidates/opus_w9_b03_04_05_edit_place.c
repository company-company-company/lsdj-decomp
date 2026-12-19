/* PhraseEditPlace: place the column's default note in an empty phrase cell. */

extern unsigned char wPhrase;
extern unsigned char wPhraseRow;
extern unsigned char wCursorMode;
extern unsigned char wSongCol;
extern unsigned char wDefaultNotes_p3[];
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address,
                          unsigned char value) nonbanked;
extern void PhraseResolveCursorNote(unsigned char value) nonbanked;

unsigned char PhraseEditPlace(void) nonbanked {
    unsigned int address = (unsigned int)(unsigned char *)((unsigned int)0xa000 + wPhraseRow);
    unsigned char note;
    unsigned char *cell;

    if (wPhraseRow >= 0x10)
        DebugTrap();
    if (wPhrase == 0xff)
        DebugTrap();
    address += (unsigned int)wPhrase << 4;
    cell = (unsigned char *)address;
    note = ReadSongByte(0, cell);
    if (note != 0 || wCursorMode == 4) {
        PhraseResolveCursorNote(note);
        return 0;
    }
    WriteSongByte(0, cell, wDefaultNotes_p3[wSongCol]);
    return 1;
}
