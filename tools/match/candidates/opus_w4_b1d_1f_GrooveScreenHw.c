extern unsigned char wGrooveRow;
extern unsigned char wSelTop;
extern unsigned char wSelBottom;
extern unsigned char wSelLeft;
extern unsigned char wSelRight;
extern unsigned char wCursorMode;
extern unsigned char wClipboardType;
extern unsigned char ComparePtrBytes(unsigned char *a, unsigned char *b) nonbanked;
extern unsigned char ReadGrooveStep(unsigned char step) nonbanked;
extern void WriteGrooveByte(unsigned char step, unsigned char value) nonbanked;
extern void GetScreenScratchCell(unsigned char col, unsigned char row,
                                 unsigned char value) nonbanked;
extern void GrooveDrawField(void) nonbanked;
extern void DrawGrooveSteps(void) nonbanked;
extern void ShowMessage(char *text) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void CopySelection(void) nonbanked;

void GrooveScreenHw(unsigned char cut) nonbanked {
    unsigned char current = wGrooveRow;
    unsigned char row = current;

    ComparePtrBytes(&wSelTop, &row);
    if (ReadGrooveStep(row)) row++;
    if (wSelTop == row) return;
    wCursorMode = 2;
    wClipboardType = 2;
    wSelLeft = 0;
    wSelRight = 1;
    wSelBottom = row;
    ShowMessage(cut ? "CUT" : "COPY");
    for (row = wSelTop; row < wSelBottom; row++) {
        unsigned char step = row;
        wGrooveRow = step;
        GrooveDrawField();
        GetScreenScratchCell(0, step, ReadGrooveStep(step));
        if (cut) WriteGrooveByte(row, step ? 0 : 6);
    }
    wGrooveRow = wSelTop;
    FarCall(0x1c, (unsigned int)CopySelection);
    DrawGrooveSteps();
}
