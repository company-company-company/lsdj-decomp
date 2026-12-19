extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern char TxtUnlim[];

void SetInstrLen5(void) nonbanked {
    unsigned char value = ReadCurInstrByte(3);
    if (!(value & 0x40)) {
        value &= 0x80;
        value += 0x40;
    } else if ((value & 0x3f) != 0x3f) {
        ++value;
    }
    WriteCurrentInstrByte(3, value);
    if (value & 0x40) {
        DrawString((char *)0x5318);
        DrawHexByte((0x3f - value) & 0x3f);
    } else {
        DrawString(TxtUnlim);
    }
}
