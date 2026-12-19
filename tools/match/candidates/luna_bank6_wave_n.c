extern unsigned char wChainRow;
extern unsigned char wChainCol;
extern unsigned char hGameboyType;
extern void DebugTrap(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;
extern unsigned char wChainColTable[0x10];

void ChainDrawCellLo(void) nonbanked {
    unsigned char palette;
    unsigned char row;
    unsigned char x;

    {
        unsigned char check = wChainRow;
        if (check & 0xf0) DebugTrap();
    }
    {
        unsigned char column = wChainCol;
        palette = column && hGameboyType;
    }
    row = wChainRow + 2;
    x = wChainColTable[wChainCol];
    DrawTextField(x, row, 2, palette);
}
