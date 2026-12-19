extern unsigned char wGrooveRow;
extern unsigned char wSelBottom;
extern char TxtPaste1D[];
extern void ShowMessage(char *text) nonbanked;
extern unsigned char GetScreenScratchCell2(unsigned char col,
                                           unsigned char row) nonbanked;
extern unsigned char wClipboardType;
extern unsigned char wSelTop;
extern void DrawGrooveSteps(void) nonbanked;
extern void WriteGrooveByte(unsigned char step, unsigned char value) nonbanked;

void GrooveRefreshRows(void) nonbanked {
    volatile unsigned char row;
    unsigned char step;
    unsigned char value;

    if (wClipboardType != 2) return;
    step = wSelBottom - wSelTop;
    if (step > 1) ShowMessage(TxtPaste1D);
    for (row = wSelTop; row < wSelBottom; row++) {
        value = GetScreenScratchCell2(0, row);
        step = wGrooveRow;
        WriteGrooveByte(step, value);
        step = ++wGrooveRow;
        if (step == 0x10) wGrooveRow = 0;
    }
    DrawGrooveSteps();
}
