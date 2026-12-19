/* Encoded instrument values: byte 11 is offset by three; byte 10 uses an
 * inverted low nibble; byte 2 merges input with its stored high nibble. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void DebugTrap(void) nonbanked;

unsigned char GetInstrByte11(void) nonbanked {
    return ReadCurInstrByte(11) + 3;
}

void SetInstrByte11(unsigned char value) nonbanked {
    WriteCurrentInstrByte(11, value - 3);
}

unsigned char GetInstrByte10(void) nonbanked {
    return 15 - (ReadCurInstrByte(10) & 15);
}

void SetInstrByte10(unsigned char value) nonbanked {
    if (value >= 16) DebugTrap();
    WriteCurrentInstrByte(10, 15 - value);
}

void SetInstrByte2(unsigned char value) nonbanked {
    WriteCurrentInstrByte(2, 15 ^ ((ReadCurInstrByte(2) & 0xf0) | value));
}

unsigned char GetInstrFlags53(void) nonbanked {
    return ReadCurInstrByte(5) & 7;
}
