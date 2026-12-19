/* PhraseCloneTableCmd: clone the instrument or table under the phrase cursor. */

extern unsigned char wAPressEnabled;
extern unsigned char wPhraseCol;
extern unsigned char wPhrase;
extern char wPhraseRow;
extern char TxtClonedTable04[];
extern unsigned char PhraseCursorOnEditCell(void) nonbanked;
extern void CloneInstrAtCursor(void) nonbanked;
extern unsigned char PhraseReadNoteSram(unsigned char phrase,
                                        unsigned char row) nonbanked;
extern unsigned char CloneTableAtCursor(void) nonbanked;
extern void ShowMessage(char *text) nonbanked;

unsigned char PhraseCloneTableCmd(void) nonbanked {
    if (wAPressEnabled || PhraseCursorOnEditCell())
        return 0;
    if (wPhraseCol == 2) {
        CloneInstrAtCursor();
        return 1;
    }
    if (wPhraseCol == 4 && PhraseReadNoteSram(wPhrase, wPhraseRow) == 1) {
        if (CloneTableAtCursor())
            ShowMessage(TxtClonedTable04);
        return 1;
    }
    return 0;
}
