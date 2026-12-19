extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern char TxtUnlim[];

void SetInstrLen4(void) nonbanked {
    unsigned char value = ReadCurInstrByte(3);
    if (value & 0x40) {
        --value;
        if (value == 0x3f) value = 0;
    }
    WriteCurrentInstrByte(3, value);
    if (value & 0x40) {
        DrawString((char *)0x52bb);
        DrawHexByte((0x3f - value) & 0x3f);
    } else {
        DrawString(TxtUnlim);
    }
}
