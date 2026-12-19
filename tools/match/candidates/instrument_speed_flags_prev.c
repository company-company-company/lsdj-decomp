/* Reverse the speed-name flags with the type-two special case. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern unsigned char GetInstrType3(void) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int function, unsigned char value) nonbanked;
extern void DrawSpeedModeName(void) nonbanked;

void SetInstrFlags56(void) nonbanked {
    unsigned char value = ReadCurInstrByte(5);
    if (value & 0x80) {
        value ^= 0x90;
    } else if (value & 0x10) {
        if (GetInstrType3()) value &= 0xaf;
        else value ^= 0x10;
    } else if (GetInstrType3()) {
        value |= 0x40;
    }
    WriteCurrentInstrByte(5, value);
    FarCallArg(1, (unsigned int)DrawSpeedModeName, value);
}
