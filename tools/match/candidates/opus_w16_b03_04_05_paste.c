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
extern char TxtPaste05[];
extern unsigned char GetScreenScratchCell2(unsigned char col, unsigned char row) nonbanked;

void TableHandleInput(void) nonbanked {
    unsigned char col, row, swap = 0, shift = 0, cmd;

    if (wClipboardType == 1) {
        if (wSelLeft != 3 || wSelRight != 5)
            return;
        shift = 1;
        wSelLeft = 2;
        wSelRight = 4;
    }
    if ((unsigned char)(wSelBottom - wSelTop) > 1)
        ShowMessage(TxtPaste05);
    if (wSelLeft == 2 && (wTableCol == 4 || wTableCol == 5))
        swap = 1;
    if (wSelLeft == 4 && (wTableCol == 2 || wTableCol == 3))
        ++swap;
    for (row = wSelTop; row < wSelBottom; ++row) {
        for (col = wSelLeft; col < wSelRight; ++col) {
            if (col == 6 && row)
                continue;
            switch (col) {
            case 0:
                GetTableEnvelope(wTableRow, GetScreenScratchCell2(0, row));
                break;
            case 1:
                GetTableTranspose(wTableRow, GetScreenScratchCell2(1, row));
                break;
            case 2:
                cmd = GetScreenScratchCell2(2 + shift, row);
                if (swap) {
                    wTableCellAPtr = 0xba80;
                    wTableCellBPtr = 0xbc80;
                    if (cmd == 10)
                        cmd = 0;
                } else {
                    wTableCellAPtr = 0xb680;
                    wTableCellBPtr = 0xb880;
                }
                WriteTableCmd1(wTableRow, cmd);
                break;
            case 3:
                if (swap) {
                    wTableCellAPtr = 0xba80;
                    wTableCellBPtr = 0xbc80;
                } else {
                    wTableCellAPtr = 0xb680;
                    wTableCellBPtr = 0xb880;
                }
                WriteTableCmd2(wTableRow, GetScreenScratchCell2(3 + shift, row));
                break;
            case 4:
                if (swap) {
                    wTableCellAPtr = 0xb680;
                    wTableCellBPtr = 0xb880;
                } else {
                    wTableCellAPtr = 0xba80;
                    wTableCellBPtr = 0xbc80;
                }
                WriteTableCmd1(wTableRow, GetScreenScratchCell2(4, row));
                break;
            case 5:
                if (swap) {
                    wTableCellAPtr = 0xb680;
                    wTableCellBPtr = 0xb880;
                } else {
                    wTableCellAPtr = 0xba80;
                    wTableCellBPtr = 0xbc80;
                }
                WriteTableCmd2(wTableRow, GetScreenScratchCell2(5, row));
                break;
            }
        }
        ++wTableRow;
        wTableRow &= 15;
    }
    if (shift) {
        wSelLeft = 3;
        wSelRight = 5;
    }
}
