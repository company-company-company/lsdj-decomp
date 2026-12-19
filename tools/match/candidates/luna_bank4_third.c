/* Scan backward from the cursor for a value <= 0x40; return 0xff if absent. */

extern unsigned char wPhrase;
extern unsigned char wPhraseRow;
extern unsigned char PhraseReadCmdVal(unsigned char phrase,
                                      unsigned char row) nonbanked;

unsigned char PhraseFindNoteFromCursor(void) nonbanked {
    unsigned char value;
    unsigned char row = wPhraseRow;
    while (row != 0xff) {
        value = PhraseReadCmdVal(wPhrase, row);
        if (value <= 0x40) return value;
        --row;
    }
    return 0xff;
}
