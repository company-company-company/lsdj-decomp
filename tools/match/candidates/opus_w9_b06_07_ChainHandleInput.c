extern unsigned char wClipboardType, wSelLeft, wSelTop, wChainCol, wChainRow;
extern volatile unsigned char hGameboyType;
extern unsigned char wChainColTable[];
extern void DrawTextField(unsigned char x, unsigned char row, unsigned char width,
                          unsigned char palette) nonbanked;

void ChainHandleInput(void) nonbanked {
    unsigned char col, row, left, top, right, bottom, cursor;
    if (wClipboardType != 3)
        return;
    cursor = wChainCol;
    if (wSelLeft < cursor) {
        left = wSelLeft;
        right = wChainCol + 1;
    } else {
        right = wSelLeft + 1;
        left = wChainCol;
    }
    if (wSelTop < wChainRow) {
        top = wSelTop;
        bottom = wChainRow + 1;
    } else {
        bottom = wSelTop + 1;
        top = wChainRow;
    }
    for (col = 0; col < 2; col++) {
        for (row = top ? top - 1 : 0; row < (bottom == 16 ? 16 : bottom + 1); row++) {
            if (col < left || col >= right || row < top || row >= bottom)
                DrawTextField(wChainColTable[col], row + 2, 2, hGameboyType ? col : 0);
        }
    }
    for (col = left; col < right; col++) {
        for (row = top; row < bottom; row++)
            DrawTextField(wChainColTable[col], row + 2, 2, hGameboyType ? 3 : 2);
    }
}
