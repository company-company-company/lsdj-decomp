/* Render the map's status letters and highlight its selected column/row. */
extern unsigned char wMapProjectCol, wMapSynthCol, wMapCol, wMapRow;
extern unsigned char wLiveMode, wInstrument;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char BgDigitPalette, BgPalette;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char style) nonbanked;
extern unsigned char ModU8(unsigned char value, unsigned char divisor) nonbanked;

void MapDrawTopRow(void) nonbanked {
    unsigned char col;
    BgDigitPalette = 4;
    BgPalette = 1;
    GetTilemapAddr(wMapProjectCol + 15, 15);
    DrawStringIndexed('P');
    GetTilemapAddr(wMapSynthCol + 15, 15);
    DrawString((char *)0x4160);
    col = wMapCol + 15;
    GetTilemapAddr(col, 17);
    DrawStringIndexed('G');
    wVramCursor = 0x9a0f;
    DrawStringIndexed(wLiveMode ? 'L' : 'S');
    DrawString((char *)0x4163);
    DrawStringIndexed(wInstrument == 0x40 ? 'W' : 'T');
    DrawTextField(15, 16, 5, 1);
    DrawTextField(col, wMapRow + 15, 1, 2);
    DrawTextField(col, ModU8(wMapRow + 1, 3) + 15, 1, 1);
    DrawTextField(col, ModU8(wMapRow + 2, 3) + 15, 1, 1);
}
