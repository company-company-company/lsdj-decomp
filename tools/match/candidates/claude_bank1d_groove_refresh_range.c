/* Bank $1D: GrooveRefreshRange. */
extern unsigned char wGrooveRow;
extern unsigned char hGameboyType;
extern unsigned char wClipboardType;
extern unsigned char wSelTop;
extern void DebugTrap(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void GrooveRefreshRange(void) nonbanked {
    unsigned char row;
    unsigned char end;
    unsigned char screenRow;
    unsigned char palette;

    if (wClipboardType != 2) return;
    row = wGrooveRow;
    if (wSelTop < row) {
        row = wSelTop;
        end = wGrooveRow + 1;
    } else {
        end = wSelTop + 1;
        row = wGrooveRow;
    }
    for (; row < end; row++) {
        screenRow = row + 2;
        if (row & 0xf0) DebugTrap();
        if (hGameboyType) palette = 3;
        else palette = 2;
        DrawTextField(2, screenRow, 2, palette);
    }
}
