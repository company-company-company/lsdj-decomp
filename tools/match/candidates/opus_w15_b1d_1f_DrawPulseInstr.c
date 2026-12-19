extern unsigned int wVramCursor;
extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void GetInstrEnv1F2(void) nonbanked;
extern void DrawFieldValue(unsigned char field, unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern void GetInstrType1F(void) nonbanked;
extern void GetInstrTable1F2(void) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address, unsigned char arg) nonbanked;
extern void DrawOnOffName(unsigned char value) nonbanked;
extern void DrawSpeedModeName(unsigned char value) nonbanked;
extern void DrawPulseDuty(unsigned char duty) nonbanked;

void DrawPulseInstr(void) nonbanked {
    unsigned char flags;

    GetInstrEnv1F2();
    wVramCursor = 0x98eb;
    flags = ReadCurInstrByte(7);
    DrawPulseDuty(flags >> 6);
    wVramCursor = 0x990b;
    DrawFieldValue(12, ReadCurInstrByte(7));
    wVramCursor = 0x9928;
    flags = ReadCurInstrByte(3);
    if (!(flags & 0x40)) {
        DrawString("UNLIM");
    } else {
        DrawString("   ");
        DrawHexByte((0x3f - flags) & 0x3f);
    }
    wVramCursor = 0x994b;
    DrawHexByte(ReadCurInstrByte(4) & 0x7f);
    wVramCursor = 0x9967;
    flags = ReadCurInstrByte(5);
    FarCallArg(1, (unsigned int)DrawSpeedModeName, flags);
    wVramCursor = 0x998a;
    FarCallArg(1, (unsigned int)DrawOnOffName, flags);
    wVramCursor = 0x99ec;
    DrawByte(ReadCurInstrByte(8));
    wVramCursor = 0x99ab;
    DrawHexByte(ReadCurInstrByte(2));
    wVramCursor = 0x99cb;
    DrawHexByte(ReadCurInstrByte(11));
    wVramCursor = 0x9a26;
    GetInstrType1F();
    wVramCursor++;
    GetInstrTable1F2();
}
