/* Advance the speed-name flags while preserving the encoded low bits. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern unsigned char GetInstrType3(void) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int function, unsigned char value) nonbanked;
extern void DrawSpeedModeName(void) nonbanked;

void SetInstrFlags55(void) nonbanked {
    unsigned char value = ReadCurInstrByte(5);
    if (value & 0x80) return;
    if (value & 0x10) {
        value ^= 0x90;
    } else if ((value & 0x40) && GetInstrType3()) {
        value ^= 0x40;
    } else {
        value |= 0x10;
    }
    WriteCurrentInstrByte(5, value);
    FarCallArg(1, (unsigned int)DrawSpeedModeName, value);
}
