extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;
extern unsigned int wVramCursor;

void GetInstrType1F(void) nonbanked {
    unsigned char *s;
    switch (ReadCurInstrByte(0)) {
    case 0:
        wVramCursor = 0x9a26;
        break;
    case 1:
        wVramCursor = 0x9a26;
        break;
    case 2:
        wVramCursor = 0x9a26;
        break;
    case 3:
        wVramCursor = 0x99c6;
        break;
    }
    if (ReadCurInstrByte(6) & 0x20) {
        s = (ReadCurInstrByte(5) & 0x08) ? "STEP" : "TICK";
    } else {
        s = " OFF";
    }
    DrawString(s);
}
