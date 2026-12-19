extern unsigned int wVramCursor;
extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void DrawFieldValue(unsigned char field, unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern void GetInstrType1F(void) nonbanked;
extern void GetInstrTable1F2(void) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address, unsigned char arg) nonbanked;
extern void DrawOnOffName(unsigned char value) nonbanked;
extern void DrawSpeedModeName(unsigned char value) nonbanked;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern void DrawStringIndexed(unsigned char value) nonbanked;
extern void FarCall(unsigned char bank, void (*function)(void)) nonbanked;
extern void DrawInstrByte12(void) nonbanked;
extern void GetInstrLen(void) nonbanked;
extern void DrawInstrByte10(void) nonbanked;
extern void DrawInstrRow14(void) nonbanked;
extern void DrawInstrByte11(void) nonbanked;
extern char WaveModeNames[];
extern unsigned char MulU8(unsigned char x, unsigned char y) nonbanked;

void DrawWaveInstr(void) nonbanked {
    unsigned char value;

    wVramCursor = 0x98a9;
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
    wVramCursor = 0x98c7;
    value = ReadCurInstrByte(5);
    FarCallArg(1, (unsigned int)DrawSpeedModeName, value);
    wVramCursor = 0x98ea;
    FarCallArg(1, (unsigned int)DrawOnOffName, value);
    wVramCursor = 0x992c;
    DrawByte(ReadCurInstrByte(8));
    FarCall(3, DrawInstrByte12);
    FarCall(3, GetInstrLen);
    FarCall(3, DrawInstrByte10);
    FarCall(3, DrawInstrRow14);
    FarCall(3, DrawInstrByte11);
    wVramCursor = 0x9965;
    value = ReadCurInstrByte(9);
    {
        unsigned char mode = value;
        DrawString(WaveModeNames + MulU8(mode < 5 ? mode : 5, 9));
    }
    wVramCursor = 0x9a26;
    GetInstrType1F();
    wVramCursor++;
    GetInstrTable1F2();
}
