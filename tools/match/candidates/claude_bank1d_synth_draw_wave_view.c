/* Bank $1D: SynthDrawWaveView. */
extern unsigned char wOverwriteEnd;
extern unsigned char hGameboyType;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void SynthDrawWaveView(void) nonbanked {
    unsigned char rightX;
    unsigned char leftX;
    unsigned char rightWidth;
    unsigned char leftWidth;
    unsigned char palette;

    if (wOverwriteEnd) {
        rightX = 0x0b;
        leftX = 4;
        rightWidth = 2;
        leftWidth = 3;
    } else {
        rightX = 4;
        leftX = 0x0b;
        rightWidth = 3;
        leftWidth = 2;
    }
    DrawTextField(leftX, 9, leftWidth, 0);
    if (hGameboyType) palette = 3;
    else palette = 2;
    DrawTextField(rightX, 9, rightWidth, palette);
}
