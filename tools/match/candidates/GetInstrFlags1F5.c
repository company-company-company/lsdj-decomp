extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;

void GetInstrFlags1F5(unsigned char mask, unsigned char field) nonbanked {
    unsigned char flags;
    if ((flags = ReadCurInstrByte(5) & mask)) {
        flags = ReadCurInstrByte(field) & 0x80;
        if (flags != 0)
            DrawString("ATK");
        else
            DrawString(" ON");
    } else {
        DrawString("OFF");
    }
}
