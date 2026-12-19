/* Bank 0 $07DA-$0823: read one cell from the screen-scratch buffer. */
extern void DebugTrap(void) nonbanked;
extern unsigned char MulU8(unsigned char left, unsigned char right) nonbanked;
extern unsigned char wClipboardBuf[6 * 0x2a];

unsigned char GetScreenScratchCell2(unsigned char row, unsigned char col) nonbanked {
    unsigned char *cell;

    if (row >= 6)
        DebugTrap();
    if (col >= 0x2a)
        DebugTrap();

    cell = wClipboardBuf + MulU8(row, 0x2a);
    return cell[col];
}
