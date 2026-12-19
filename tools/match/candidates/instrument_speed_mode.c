/* Low-three-bit speed-mode selection with type-dependent drawing. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void FarCallArg(unsigned char bank, void (*function)(unsigned char), unsigned char value) nonbanked;
extern void DrawSpeedGlyph(unsigned char value) nonbanked;
extern void DrawSpeedModeName(unsigned char value) nonbanked;

void SetInstrFlags54(unsigned char value) nonbanked {
    unsigned char old = ReadCurInstrByte(5);
    /* This conversion reproduces the period compiler's intermediate byte
     * register; a combined read/mask/OR expression miscompiles in SDCC 2.2.1. */
    old = (signed char)old & 0xf8;
    value |= old;
    WriteCurrentInstrByte(5, value);
    FarCallArg(1, ReadCurInstrByte(0) == 3 ? DrawSpeedGlyph : DrawSpeedModeName, value);
}

unsigned char GetInstrType3(void) nonbanked {
    return ReadCurInstrByte(0) - 2;
}
