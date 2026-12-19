extern unsigned char wClipboardType;
extern unsigned char wPhraseCol;
extern unsigned char wPhraseRow;
extern unsigned char wSelLeft;
extern unsigned char wSelTop;
extern void InstrHReadCursorCell(unsigned char col, unsigned char row) nonbanked;
extern void DrawPhraseCellValue(unsigned char col, unsigned char row) nonbanked;

void PastePhraseSelection(void) nonbanked {
    unsigned char col, row;
    unsigned char left, top, right, bottom;

    if (wClipboardType != 1) return;
    {
        unsigned char cursor = wPhraseCol;
        if (wSelLeft < cursor) {
            left = wSelLeft;
            right = wPhraseCol + 1;
        } else {
            right = wSelLeft + 1;
            left = wPhraseCol;
        }
    }
    if (wSelTop < wPhraseRow) {
        top = wSelTop;
        bottom = wPhraseRow + 1;
    } else {
        bottom = wSelTop + 1;
        top = wPhraseRow;
    }
    for (col = left ? left - 1 : 0; col < (right == 5 ? 5 : right + 1); col++) {
        for (row = top ? top - 1 : 0; row < (bottom == 16 ? 16 : bottom + 1); row++) {
            if (col < left || col >= right || row < top || row >= bottom)
                InstrHReadCursorCell(col, row);
        }
    }
    for (col = left; col < right; col++) {
        for (row = top; row < bottom; row++)
            DrawPhraseCellValue(col, row);
    }
}
