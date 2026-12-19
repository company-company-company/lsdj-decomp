extern unsigned char ClipboardType;
extern unsigned char TableCol;
extern unsigned char TableRow;
extern unsigned char SelLeft;
extern unsigned char SelTop;
extern unsigned char SelRight;
extern unsigned char SelBottom;
extern unsigned int TableCellAPtr;
extern unsigned int TableCellBPtr;

extern void ShowMessage(unsigned char *text) nonbanked;
extern unsigned char GetScreenScratchCell2(unsigned char col,
                                           unsigned char row) nonbanked;
extern void GetTableEnvelope(unsigned char row, unsigned char value) nonbanked;
extern void GetTableTranspose(unsigned char row, unsigned char value) nonbanked;
extern void WriteTableCmd1(unsigned char row, unsigned char value) nonbanked;
extern void WriteTableCmd2(unsigned char row, unsigned char value) nonbanked;

void TableHandleInput(void) nonbanked {
    unsigned char colWork;
    unsigned char topWork;
    unsigned char normalizeTop;
    unsigned char pasteSelection;

    normalizeTop = 0;
    pasteSelection = 0;
    if (ClipboardType == 1) {
        if (SelLeft != 3 || SelRight != 5)
            return;
        pasteSelection = 1;
        SelLeft = 2;
        SelRight = 4;
    }
    if ((unsigned char)(SelBottom - SelTop) > 1)
        ShowMessage((unsigned char *)0x6764);
    if (SelLeft == 2 && (TableCol == 4 || TableCol == 5))
        normalizeTop = 1;
    if (SelLeft == 4 && (TableCol == 2 || TableCol == 3))
        normalizeTop++;

    topWork = SelTop;
    while (topWork < SelBottom) {
        colWork = SelLeft;
        while (colWork < SelRight) {
            if (colWork == 6) {
                if (topWork != 0)
                    goto nextColumn;
            } else if (colWork <= 5) {
                switch (colWork) {
                case 0: {
                    unsigned char value;
                    value = GetScreenScratchCell2(0, topWork);
                    GetTableEnvelope(TableRow, value);
                    break;
                }
                case 1: {
                    unsigned char value;
                    value = GetScreenScratchCell2(1, topWork);
                    GetTableTranspose(TableRow, value);
                    break;
                }
                case 2: {
                    unsigned char value;
                    value = GetScreenScratchCell2(pasteSelection + 2, topWork);
                    if (normalizeTop) {
                        TableCellAPtr = 0xba80; TableCellBPtr = 0xbc80;
                        if (value == 0x0a) value = 0;
                    } else {
                        TableCellAPtr = 0xb680; TableCellBPtr = 0xb880;
                    }
                    WriteTableCmd1(TableRow, value);
                    break;
                }
                case 3: {
                    unsigned char value;
                    if (normalizeTop) {
                        TableCellAPtr = 0xba80; TableCellBPtr = 0xbc80;
                    } else {
                        TableCellAPtr = 0xb680; TableCellBPtr = 0xb880;
                    }
                    value = GetScreenScratchCell2(pasteSelection + 3, topWork);
                    WriteTableCmd2(TableRow, value);
                    break;
                }
                case 4: {
                    unsigned char value;
                    if (normalizeTop) {
                        TableCellAPtr = 0xb680; TableCellBPtr = 0xb880;
                    } else {
                        TableCellAPtr = 0xba80; TableCellBPtr = 0xbc80;
                    }
                    value = GetScreenScratchCell2(4, topWork);
                    WriteTableCmd1(TableRow, value);
                    break;
                }
                case 5: {
                    unsigned char value;
                    if (normalizeTop) {
                        TableCellAPtr = 0xb680; TableCellBPtr = 0xb880;
                    } else {
                        TableCellAPtr = 0xba80; TableCellBPtr = 0xbc80;
                    }
                    value = GetScreenScratchCell2(5, topWork);
                    WriteTableCmd2(TableRow, value);
                    break;
                }
                }
            }
nextColumn:
            ++colWork;
        }
        ++TableRow;
        TableRow &= 0x0f;
        ++topWork;
    }
    if (pasteSelection) {
        SelLeft = 3;
        SelRight = 5;
    }
}
