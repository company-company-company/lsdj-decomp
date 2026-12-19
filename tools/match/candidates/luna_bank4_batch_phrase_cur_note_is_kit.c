/* PhraseCurNoteIsKit: test whether the cursor note uses kit instrument 2. */

extern unsigned char PhraseFindNoteFromCursor(void) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;

unsigned char PhraseCurNoteIsKit(void) nonbanked {
    unsigned char note = PhraseFindNoteFromCursor();
    return note < 0x40 ? ReadInstrByte(note, 0) == 2 : 0;
}
