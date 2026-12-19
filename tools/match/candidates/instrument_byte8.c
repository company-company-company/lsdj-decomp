/* Saturating byte-8 adjustment and the byte-5 bit-3 getter. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;

void SetInstrByte8(void) nonbanked {
    unsigned char value = ReadCurInstrByte(8);
    if (value < 15) {
        ++value;
        WriteCurrentInstrByte(8, value);
        DrawByte(value);
    }
}

void SetInstrByte82(void) nonbanked {
    unsigned char value = ReadCurInstrByte(8);
    if (value) {
        --value;
        WriteCurrentInstrByte(8, value);
        DrawByte(value);
    }
}

unsigned char GetInstrByte5Flag8(void) nonbanked {
    return ReadCurInstrByte(5) & 8;
}
