/* Update instrument byte 5 and redraw the bank-1 ON/OFF field.
 * The two inherited Get... names actually set and clear bit 5. */
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void DrawOnOffName(unsigned char value) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int function,
                       unsigned char value) nonbanked;

void SetInstrFlags5(unsigned char value) nonbanked {
    WriteCurrentInstrByte(5, value);
    FarCallArg(1, (unsigned int)DrawOnOffName, value);
}

void GetInstrFlags52(void) nonbanked {
    SetInstrFlags5(ReadCurInstrByte(5) | 0x20);
}

void GetInstrFlags5(void) nonbanked {
    SetInstrFlags5(ReadCurInstrByte(5) & 0xdf);
}
