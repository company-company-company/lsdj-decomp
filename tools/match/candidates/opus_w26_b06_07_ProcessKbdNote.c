extern unsigned char wKbdHeldNote, wKbdArmed, wKbdNoteQueued, wKbdTranspose;
extern unsigned char wPlayMode, wCurrentScreen, wSongCol, wPhraseRow;
extern unsigned char wAPressEnabled, wButtons;
extern unsigned char KeyboardNoteMap[], KeyboardFnMap[];
extern unsigned char PhraseCheckColFD(unsigned char row) nonbanked;
extern unsigned char FarCallArgByte(unsigned char bank, unsigned int function,
                                    unsigned char argument) nonbanked;

unsigned char ProcessKbdNote(unsigned char key) nonbanked {
    unsigned char note, useFunctions, editPhrase;

    /* Bit 7 marks a key release. Only phrase editing tracks a held note. */
    if (!(key & 0x80)) {
        editPhrase = 0;
        if (wPlayMode && !wKbdHeldNote) {
            useFunctions = wKbdArmed;
        } else if (wCurrentScreen == 1) {
            editPhrase = 1;
            useFunctions = (wSongCol == 3) ||
                !FarCallArgByte(4, (unsigned int)PhraseCheckColFD, wPhraseRow);
        } else {
            return 0;
        }
        if (useFunctions) {
            note = KeyboardFnMap[key];
            if (!note)
                return 0;
        } else {
            note = KeyboardNoteMap[key];
            if (!note)
                return 0;
            note += wKbdTranspose;
            if (note > 0x6c)
                return 0;
        }
        if (editPhrase) {
            if (wKbdHeldNote != note) {
                wKbdHeldNote = note;
                wAPressEnabled = 1;
                wButtons = 0;
            }
        } else if (useFunctions) {
            /* A function key updates one nibble of the queued command. */
            wKbdNoteQueued &= (note & 15) ? 0xf0 : 0x0f;
            wKbdNoteQueued |= note;
        } else {
            wKbdNoteQueued = note;
        }
    } else if (wCurrentScreen == 1) {
        key &= 0x7f;
        useFunctions = (wSongCol == 3) ||
            !FarCallArgByte(4, (unsigned int)PhraseCheckColFD, wPhraseRow);
        if (useFunctions != 0) {
            note = KeyboardFnMap[key];
        } else {
            note = KeyboardNoteMap[key];
            note += wKbdTranspose;
        }
        if (note == wKbdHeldNote)
            wKbdHeldNote = 0;
    }
    return wKbdHeldNote ? 0x10 : 0;
}
