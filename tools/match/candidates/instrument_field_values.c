/* Byte-9 gates for two field renderers and the inverted low nibble of byte 2. */
extern unsigned int VramCursor;
extern unsigned char InstrByte9IsZero(void) nonbanked;
extern unsigned char GetInstrByte10(void) nonbanked;
extern unsigned char GetInstrByte11(void) nonbanked;
extern unsigned char GetInstrByte9(void) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern char TxtInstrDashes3[];

void DrawInstrByte10(void) nonbanked {
    VramCursor = 0x99cc;
    if (InstrByte9IsZero()) {
        DrawStringIndexed('-');
    } else {
        DrawByte(GetInstrByte10());
    }
}

void DrawInstrByte11(void) nonbanked {
    VramCursor = 0x99ab;
    if (InstrByte9IsZero()) {
        DrawString(TxtInstrDashes3);
    } else {
        DrawHexByte(GetInstrByte11() + 1);
    }
}

unsigned char GetInstrByte2(void) nonbanked {
    return 15 ^ (ReadCurInstrByte(2) & 15);
}

void DrawInstrRow14(void) nonbanked {
    unsigned char value;
    VramCursor = 0x99ec;
    switch (GetInstrByte9()) {
    case 2:
    case 3:
    case 4:
        value = GetInstrByte10() - GetInstrByte2();
        if (value & 0xf0) value = 0;
        DrawByte(value);
        break;
    default:
        DrawStringIndexed('-');
        break;
    }
}
