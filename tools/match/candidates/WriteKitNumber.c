extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void WriteCurrentInstrByte(unsigned char field, unsigned char value) nonbanked;

void WriteKitNumber(unsigned char field, unsigned char kit) nonbanked {
    unsigned char value = ReadCurInstrByte(field);
    unsigned int flags = (int)value & (unsigned int)0xc0;
    WriteCurrentInstrByte(field, flags | kit);
}
