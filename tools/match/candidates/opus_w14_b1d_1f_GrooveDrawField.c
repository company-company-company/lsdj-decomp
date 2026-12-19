extern unsigned char wGrooveRow;
extern void DebugTrap(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;

void GrooveDrawField(void) nonbanked {
    unsigned char palette;
    {
        unsigned char row = wGrooveRow;
        if (row & 0xf0) DebugTrap();
    }
    if (wGrooveRow & 2) palette = 0;
    else palette = 1;
    DrawTextField(2, wGrooveRow + 2, 2, palette);
}
