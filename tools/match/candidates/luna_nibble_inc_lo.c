extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern void DrawCurrentInstrField(void) nonbanked;
extern void GetInstrType(void) nonbanked;
extern void InstrEnvelopeChanged(void) nonbanked;

void InstrFieldIncLo(unsigned char offset) nonbanked {
    unsigned char value = ReadCurInstrByte(offset);
    if ((value & 0x0f) == 0x0f) return;
        ++value;
        WriteCurrentInstrByte(offset, value);
        FarCallPointer(0x1f, DrawCurrentInstrField);
        GetInstrType();
        InstrEnvelopeChanged();
}
