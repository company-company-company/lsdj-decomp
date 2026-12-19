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
extern void DrawSpeedGlyph(unsigned char value) nonbanked;

void DrawNoiseInstr(void) nonbanked {
    unsigned char flags;

    wVramCursor = 0x98a5;
    GetInstrEnv1F2();
    wVramCursor = 0x98eb;
    DrawFieldValue(12, ReadCurInstrByte(7));
    wVramCursor = 0x9908;
    flags = ReadCurInstrByte(3);
    if (!(flags & 0x40)) {
        DrawString("UNLIM");
    } else {
        DrawString("   ");
        DrawHexByte((0x3f - flags) & 0x3f);
    }
    wVramCursor = 0x9929;
    DrawString(ReadCurInstrByte(2) ? "SAFE" : "FREE");
    wVramCursor = 0x994b;
    flags = ReadCurInstrByte(5);
    FarCallArg(1, (unsigned int)DrawSpeedGlyph, flags);
    wVramCursor = 0x996a;
    FarCallArg(1, (unsigned int)DrawOnOffName, flags);
    wVramCursor = 0x998c;
    DrawByte(ReadCurInstrByte(8));
    wVramCursor = 0x99c6;
    GetInstrType1F();
    wVramCursor++;
    GetInstrTable1F2();
}
