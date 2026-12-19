extern unsigned char FileReadInstrByte(unsigned char field) nonbanked;
extern void FileWriteInstrByte(unsigned char field, unsigned char value) nonbanked;
void FileUpgradeV17bPulse(void) nonbanked { unsigned char value = FileReadInstrByte(7); value <<= 1; value &= 0x78; FileWriteInstrByte(0x0b, value); }
