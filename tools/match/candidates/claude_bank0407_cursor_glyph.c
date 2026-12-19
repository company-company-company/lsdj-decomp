/* Bank 04: position the VRAM cursor on the phrase cursor column. */

extern unsigned char wPhraseDrawMode;
extern unsigned char wPhraseCol;
extern unsigned char PhraseCursorCols[5];    /* $429e: 2,2,6,9,10 */
extern unsigned char PhraseCursorColsAlt[5]; /* $42a3: 2,5,9,12,13 */
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;

void PhraseDrawCursorGlyph(unsigned char row) nonbanked {
    unsigned char y = row + 2;
    unsigned char *cols;

    cols = wPhraseDrawMode ? PhraseCursorColsAlt : PhraseCursorCols;
    GetTilemapAddr(cols[wPhraseCol], y);
}
