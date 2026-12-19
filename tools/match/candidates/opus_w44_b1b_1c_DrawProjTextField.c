/* Project frame. Select the border tiles after clearing each cell. */
extern unsigned char hGameboyType;
extern const unsigned char *wStringSrc;
/* UiCharMap starts at the space character. */
extern const unsigned char UiCharMap, IdentityCharMap[];
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringIndexed(unsigned char ch) nonbanked;

void DrawProjTextField(unsigned char x, unsigned char y,
                       unsigned char width, unsigned char height) nonbanked {
    unsigned char col, row, bottom, right, left, onRight;

    col = x;
    bottom = y + height;
    right = x + width;

    for (; col < right; ++col) {
        row = y;
        left = col == x;
        /* Read the bound indirectly so SDCC keeps the test in the column loop. */
        onRight = col == (unsigned char)(*(&right) - 1);
        wStringSrc = &UiCharMap + (unsigned int)(-32);
        for (; row < bottom; ++row) {
            DrawTextField(col, row, 1, 0);
            GetTilemapAddr(col, row);
            wStringSrc = IdentityCharMap;
            hBgPalette = hGameboyType ? 0x48 : 0xd2;
            if (left) {
                if (row == y) DrawStringIndexed(0);
                else if (row == (unsigned char)(bottom - 1)) DrawStringIndexed(3);
                else DrawStringIndexed(7);
            } else if (onRight) {
                if (row == y) DrawStringIndexed(1);
                else if (row == (unsigned char)(bottom - 1)) DrawStringIndexed(2);
                else DrawStringIndexed(5);
            } else if (row == y) {
                DrawStringIndexed(4);
            } else if (row == (unsigned char)(bottom - 1)) {
                DrawStringIndexed(6);
            } else {
                hBgDigitPalette = 4;
                hBgPalette = 1;
                DrawStringIndexed(2);
            }
        }
    }
    wStringSrc = &UiCharMap + (unsigned int)(-32);
    hBgDigitPalette = 4;
    hBgPalette = 1;
}
