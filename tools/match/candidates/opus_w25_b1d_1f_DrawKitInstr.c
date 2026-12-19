extern unsigned int wVramCursor;
extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void DrawFieldValue(unsigned char field, unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void GetInstrType1F(void) nonbanked;
extern void GetInstrTable1F2(void) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address, unsigned char arg) nonbanked;
extern void DrawKitDistName(unsigned char value) nonbanked;
extern void DrawSpeedModeName(unsigned char value) nonbanked;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern void DrawStringIndexed(unsigned char value) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawKitNameCell(unsigned char kit) nonbanked;
extern void DrawTableFlag(void) nonbanked;

void DrawKitInstr(void) nonbanked {
    unsigned char value;

    wVramCursor = 0x98a4;
    value = ReadCurInstrByte(2) & 63;
    DrawKitNameCell(value);
    wVramCursor = 0x98c4;
    value = ReadCurInstrByte(9) & 63;
    DrawKitNameCell(value);
    wVramCursor = 0x9909;
    value = ReadCurInstrByte(1);
    switch (value & 0x60) {
    case 0x20: value = '3'; break;
    case 0x40: value = '2'; break;
    case 0x60: value = '1'; break;
    default: value = '0'; break;
    }
    {
        signed char digit = value;
        DrawStringIndexed(digit);
    }
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawStringIndexed('/');
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    DrawFieldValue(12, ReadCurInstrByte(7));
    wVramCursor = 0x99a6;
    DrawTableFlag();
    wVramCursor = 0x99c9;
    if ((ReadCurInstrByte(2) & 0x40) != 0) DrawString("0.5");
    else DrawString("  1");
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawStringIndexed('X');
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    wVramCursor = 0x99e8;
    value = ReadCurInstrByte(10);
    FarCallArg(3, (unsigned int)DrawKitDistName, value);
    wVramCursor = 0x994b;
    DrawHexByte(ReadCurInstrByte(8));
    wVramCursor = 0x9968;
    value = ReadCurInstrByte(12);
    DrawHexByte(value);
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawStringIndexed('/');
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    value = ReadCurInstrByte(13);
    DrawHexByte(value);
    wVramCursor = 0x9986;
    value = ReadCurInstrByte(3);
    if (value != 0) {
        DrawStringTile20();
        DrawHexByte(value);
    } else DrawString("ALL");
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawStringIndexed('/');
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    value = ReadCurInstrByte(11);
    if (value != 0) {
        DrawStringTile20();
        DrawHexByte(value);
    } else DrawString("ALL");
    wVramCursor = 0x9927;
    FarCallArg(1, (unsigned int)DrawSpeedModeName, ReadCurInstrByte(5));
    wVramCursor = 0x9a26;
    GetInstrType1F();
    wVramCursor++;
    GetInstrTable1F2();
}
