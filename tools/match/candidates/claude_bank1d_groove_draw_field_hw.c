/* Bank $1D: GrooveDrawFieldHw. */
extern unsigned char wGrooveRow;
extern unsigned char hGameboyType;
extern void DebugTrap(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void GrooveDrawFieldHw(void) nonbanked {
    unsigned char palette;

    {
        unsigned char row = wGrooveRow;
        if (row & 0xf0) DebugTrap();
    }
    if (hGameboyType) palette = 3;
    else palette = 2;
    DrawTextField(2, wGrooveRow + 2, 2, palette);
}
