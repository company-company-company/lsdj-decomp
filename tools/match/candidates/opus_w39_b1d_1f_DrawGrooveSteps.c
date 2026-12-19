extern unsigned char wGroove;
extern unsigned char wGrooveRow;
extern unsigned char hGameboyType;
extern unsigned char wSongReadBuf[16];
extern char TxtGrooveRowBlank[];
extern char TxtGrooveRowTail[];
extern void DrawStringTile20(void) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void ReadSongBytes(unsigned char bank, unsigned int address,
                          unsigned char *destination) nonbanked;
extern void DrawGrooveRow(void) nonbanked;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void DrawGrooveSteps(void) nonbanked {
    unsigned char step;
    unsigned char value;

    if (wGroove >= 0x20) DebugTrap();
    ReadSongBytes(0, ((unsigned int)wGroove << 4) + (unsigned int)0xb090, wSongReadBuf);
    hBgDigitPalette = 4;
    hBgPalette = 1;
    for (step = 0; step < 0x10; step++) {
        GetTilemapAddr(1, step + 2);
        value = wSongReadBuf[step];
        if (!value) {
            DrawString(TxtGrooveRowBlank);
        } else {
            DrawStringTile20();
            DrawHexByte(value);
            DrawString(TxtGrooveRowTail);
        }
        if (step == wGrooveRow) value = hGameboyType ? 3 : 2;
        else value = (step & 2) ? 0 : 1;
        DrawTextField(2, step + 2, 2, value);
    }
    DrawGrooveRow();
}
