/* Instrument byte access and table-enable flag (byte 6, bit 5). */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;

unsigned char GetInstrByte9(void) nonbanked {
    return ReadCurInstrByte(9);
}

unsigned char InstrByte9IsZero(void) nonbanked {
    return GetInstrByte9() == 0;
}

unsigned char GetInstrTable(void) nonbanked {
    return (ReadCurInstrByte(6) & 0x20) ? 1 : 0;
}

void SetInstrTable(void) nonbanked {
    WriteCurrentInstrByte(6, ReadCurInstrByte(6) | 0x20);
}
