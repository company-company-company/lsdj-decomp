extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;

void GetInstrTable1F2(void) nonbanked {
    signed char v = ReadCurInstrByte(6);
    if (v & 0x20)
        DrawHexByte(v & 0x1f);
    else
        DrawString("--");
}
