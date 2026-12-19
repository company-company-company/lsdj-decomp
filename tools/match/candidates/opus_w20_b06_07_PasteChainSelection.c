/* Far calls pass the 16-bit address separately from the ROM bank. */
typedef void (*BankTarget)(void);

extern unsigned char wClipboardType, wCursorMode, wChain, wChainCol, wChainRow;
extern unsigned char wSelLeft, wSelRight, wSelTop, wSelBottom;
extern char TxtCut[], TxtChainCopy[];
extern void ComparePtrBytes(unsigned char *a, unsigned char *b) nonbanked;
extern void ChainDrawCellLo(void) nonbanked;
extern unsigned char FarCallArg2(unsigned char bank, BankTarget address,
                                 unsigned char first, unsigned char second) nonbanked;
extern void FarCallArg3(unsigned char bank, BankTarget address, unsigned char first,
                        unsigned char second, unsigned char third) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void SndGetChainPhrase(void), WriteChainPhrase(void), CopySelection(void);
extern unsigned char ChainReadTrans(unsigned char chain, unsigned char row) nonbanked;
extern void ChainReadChainCell(unsigned char chain, unsigned char row, unsigned char transpose) nonbanked;
extern void GetScreenScratchCell(unsigned char x, unsigned char y, unsigned char value) nonbanked;
extern void ShowMessage(char *message) nonbanked;
extern void DrawChainScreen(void) nonbanked;

void PasteChainSelection(unsigned char cut) nonbanked {
    unsigned char col, row;
    if (wClipboardType != 3)
        return;
    wCursorMode = 2;
    wSelRight = wChainCol;
    wSelBottom = wChainRow;
    ComparePtrBytes(&wSelLeft, &wSelRight);
    ComparePtrBytes(&wSelTop, &wSelBottom);
    wSelRight++;
    wSelBottom++;
    for (col = wSelLeft; col < wSelRight; col++) {
        for (row = wSelTop; row < wSelBottom; row++) {
            wChainCol = col;
            wChainRow = row;
            ChainDrawCellLo();
            switch (col) {
            case 0:
                GetScreenScratchCell(0, row,
                    FarCallArg2(2, (BankTarget)(unsigned int)SndGetChainPhrase, wChain, row));
                if (cut)
                    FarCallArg3(0x1f, (BankTarget)(unsigned int)WriteChainPhrase, wChain, row, 0xff);
                break;
            case 1:
                GetScreenScratchCell(1, row, ChainReadTrans(wChain, row));
                if (cut)
                    ChainReadChainCell(wChain, row, 0);
                break;
            }
        }
    }
    FarCall(0x1c, (unsigned int)CopySelection);
    wChainCol = wSelLeft;
    wChainRow = wSelTop;
    ShowMessage(cut ? TxtCut : TxtChainCopy);
    DrawChainScreen();
}
