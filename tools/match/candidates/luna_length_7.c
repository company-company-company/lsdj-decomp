extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern char TxtUnlim[];

void SetInstrLen7(void) nonbanked {
    unsigned char value = ReadCurInstrByte(3);
    if (!(value & 0x40)) {
        value = 0x4f;
    } else if ((value & 0x3f) < 0x30) {
        value += 0x10;
    } else {
        value |= 0x3f;
    }
    WriteCurrentInstrByte(3, value);
    if (value & 0x40) {
        DrawString((char *)0x53da);
        DrawHexByte((0x3f - value) & 0x3f);
    } else {
        DrawString(TxtUnlim);
    }
}
