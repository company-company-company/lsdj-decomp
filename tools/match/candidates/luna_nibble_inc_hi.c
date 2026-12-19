extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern void DrawCurrentInstrField(void) nonbanked;
extern void GetInstrType(void) nonbanked;
extern void InstrEnvelopeChanged(void) nonbanked;

void InstrFieldIncHi(unsigned char offset) nonbanked {
    unsigned char value = ReadCurInstrByte(offset);
    if ((value & 0xf0) == 0xf0) return;
        value += 0x10;
        WriteCurrentInstrByte(offset, value);
        FarCallPointer(0x1f, DrawCurrentInstrField);
        GetInstrType();
        InstrEnvelopeChanged();
}
