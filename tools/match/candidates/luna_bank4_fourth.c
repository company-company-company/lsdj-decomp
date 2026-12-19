/* PhraseResolveCursorNote: cache the entered note and update kit instruments. */

extern unsigned char wSongCol;
extern unsigned char wCursorMode;
extern unsigned char PhraseFindNoteFromCursor(void) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;
extern void WriteInstrByte(unsigned char instrument, unsigned char field,
                           unsigned char value) nonbanked;

extern unsigned char PhraseCursorNotes[];

void PhraseResolveCursorNote(unsigned char value) nonbanked {
    unsigned char note;
    PhraseCursorNotes[wSongCol] = value;
    if (wSongCol == 3) {
        if (wCursorMode != 4) {
            note = PhraseFindNoteFromCursor();
            if (note < 0x40) {
                if (ReadInstrByte(note, 0) == 3)
                    WriteInstrByte(note, 4, value);
            }
        }
    }
}
