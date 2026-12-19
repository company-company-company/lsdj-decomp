/* Bank 0 $0908-$0952: write one cell in the screen-scratch buffer. */
extern void DebugTrap(void) nonbanked;
extern unsigned char MulU8(unsigned char left, unsigned char right) nonbanked;
extern unsigned char wClipboardBuf[6 * 0x2a];

void GetScreenScratchCell(unsigned char row, unsigned char col,
                          unsigned char value) nonbanked {
    unsigned char *cell;

    if (row >= 6)
        DebugTrap();
    if (col >= 0x2a)
        DebugTrap();

    cell = wClipboardBuf + MulU8(row, 0x2a);
    cell[col] = value;
}
