/* PhraseReadCmdValCursor: read command value at the current phrase cursor. */

extern unsigned char wPhrase;
extern unsigned char wPhraseRow;
extern unsigned char PhraseReadCmdVal(unsigned char phrase,
                                      unsigned char row) nonbanked;

unsigned char PhraseReadCmdValCursor(void) nonbanked {
    unsigned char row = wPhraseRow;
    return PhraseReadCmdVal(wPhrase, row);
}
