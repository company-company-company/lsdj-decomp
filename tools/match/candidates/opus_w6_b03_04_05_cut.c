extern unsigned char wClipboardType;
extern unsigned char wSelLeft;
extern unsigned char wSelRight;
extern unsigned char wSelTop;
extern unsigned char wSelBottom;
extern unsigned char wTableCol;
extern unsigned char wTableRow;
extern unsigned int wTableCellAPtr;
extern unsigned int wTableCellBPtr;
extern void ShowMessage(char *message) nonbanked;
extern void GetTableEnvelope(unsigned char row, unsigned char value) nonbanked;
extern void GetTableTranspose(unsigned char row, unsigned char value) nonbanked;
extern void WriteTableCmd1(unsigned char row, unsigned char value) nonbanked;
extern void WriteTableCmd2(unsigned char row, unsigned char value) nonbanked;
extern unsigned char TableReadEnv(unsigned char row) nonbanked;
extern unsigned char TableReadTrans(unsigned char row) nonbanked;
extern unsigned char TableGetCellA(unsigned char row) nonbanked;
extern unsigned char TableGetCellB(unsigned char row) nonbanked;
extern unsigned char wCursorMode;
extern char TxtCut05[];
extern char TxtCopy05[];
extern void ComparePtrBytes(unsigned char *a, unsigned char *b) nonbanked;
extern void GetScreenScratchCell(unsigned char col, unsigned char row, unsigned char value) nonbanked;
extern void TableColumnLookup(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void CopySelection(void);
extern void DrawTableScreen(void) nonbanked;

void CutCopyTableSelection(unsigned char cut) nonbanked {
    unsigned char col, row;

    if (wClipboardType != 5)
        return;
    ShowMessage(cut ? TxtCut05 : TxtCopy05);
    wCursorMode = 2;
    wSelRight = wTableCol;
    wSelBottom = wTableRow;
    ComparePtrBytes(&wSelLeft, &wSelRight);
    ComparePtrBytes(&wSelTop, &wSelBottom);
    if (wSelLeft == 3)
        --wSelLeft;
    if (wSelLeft == 5)
        --wSelLeft;
    if (wSelRight == 2)
        ++wSelRight;
    if (wSelRight == 4)
        ++wSelRight;
    ++wSelRight;
    ++wSelBottom;
    for (col = wSelLeft; col < wSelRight; ++col) {
        for (row = wSelTop; row < wSelBottom; ++row) {
            if (col == 6 && row)
                continue;
            wTableCol = col;
            wTableRow = row;
            TableColumnLookup();
            switch (col) {
            case 0:
                GetScreenScratchCell(0, row, TableReadEnv(row));
                if (cut)
                    GetTableEnvelope(row, 0);
                break;
            case 1:
                GetScreenScratchCell(1, row, TableReadTrans(row));
                if (cut)
                    GetTableTranspose(row, 0);
                break;
            case 2:
                wTableCellAPtr = 0xb680;
                wTableCellBPtr = 0xb880;
                GetScreenScratchCell(2, row, TableGetCellA(row));
                if (cut)
                    WriteTableCmd1(row, 0);
                break;
            case 3:
                wTableCellAPtr = 0xb680;
                wTableCellBPtr = 0xb880;
                GetScreenScratchCell(3, row, TableGetCellB(row));
                if (cut)
                    WriteTableCmd2(row, 0);
                break;
            case 4:
                wTableCellAPtr = 0xba80;
                wTableCellBPtr = 0xbc80;
                GetScreenScratchCell(4, row, TableGetCellA(row));
                if (cut)
                    WriteTableCmd1(row, 0);
                break;
            case 5:
                wTableCellAPtr = 0xba80;
                wTableCellBPtr = 0xbc80;
                GetScreenScratchCell(5, row, TableGetCellB(row));
                if (cut)
                    WriteTableCmd2(row, 0);
                break;
            }
        }
    }
    wTableCol = wSelLeft;
    wTableRow = wSelTop;
    FarCall(0x1c, (unsigned int)CopySelection);
    DrawTableScreen();
}
