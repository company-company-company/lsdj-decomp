/* Display instrument byte 12 as a signed hexadecimal offset. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern unsigned int VramCursor;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;

void DrawInstrByte12(void) nonbanked {
    unsigned char value = ReadCurInstrByte(12);
    VramCursor = 0x990a;
    if (value & 0x80) {
        DrawStringIndexed('-');
        DrawHexByte(-value);
    } else {
        DrawStringTile20();
        DrawHexByte(value);
    }
}
