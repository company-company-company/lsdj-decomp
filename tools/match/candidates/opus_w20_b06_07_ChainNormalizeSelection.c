/* Far calls pass the 16-bit address separately from the ROM bank. */
typedef void (*BankTarget)(void);

/* Bank 06 chain-screen PASTE: write the clipboard rectangle at the cursor. */

extern unsigned char wSelLeft, wSelTop, wSelRight, wSelBottom;
extern unsigned char wChain, wChainRow;
extern char TxtPaste2[];

extern unsigned char GetScreenScratchCell2(unsigned char column, unsigned char row) nonbanked;
extern void FarCallArg3(unsigned char bank, BankTarget address, unsigned char first,
                        unsigned char second, unsigned char third) nonbanked;
extern void WriteChainPhrase(void);
extern void ChainReadChainCell(unsigned char chain, unsigned char row,
                               unsigned char transpose) nonbanked;
extern void ShowMessage(char *text) nonbanked;

void ChainNormalizeSelection(void) nonbanked {
    unsigned char column;
    unsigned char row;

    for (row = wSelTop; row < wSelBottom; row++) {
        for (column = wSelLeft; column < wSelRight; column++) {
            switch (column) {
            case 0:
                FarCallArg3(0x1f, (BankTarget)(unsigned int)WriteChainPhrase, wChain, wChainRow,
                            GetScreenScratchCell2(0, row));
                break;
            case 1:
                ChainReadChainCell(wChain, wChainRow, GetScreenScratchCell2(1, row));
                break;
            }
        }
        wChainRow++;
        wChainRow = (signed char)wChainRow & 0x0f;
    }
    if (wSelBottom - wSelTop > 1)
        ShowMessage(TxtPaste2);
}
