/* Inherited name: returns whether either cursor coordinate is outside selection. */

extern unsigned char wPhraseRow;
extern unsigned char wSelTop;
extern unsigned char wPhraseCol;
extern unsigned char wSelLeft;

unsigned char PhraseCursorOnEditCell(void) nonbanked {
    unsigned char row = !(wSelTop == wPhraseRow);
    unsigned char col = !(wSelLeft == wPhraseCol);
    return row || col;
}
