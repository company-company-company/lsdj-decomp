extern unsigned char FileReadInstrByte(unsigned char field) nonbanked;
extern void FileWriteInstrByte(unsigned char field, unsigned char value) nonbanked;
void FileUpgradeV3Kit(void) nonbanked {
    unsigned char value = FileReadInstrByte(5);
    switch ((char)value & 6) {
    case 0x02:
        value |= 0x10;
        break;
    case 0x04:
        value |= 0x80;
        break;
    }
    value = (char)value & 0xf9; value |= 1; FileWriteInstrByte(5, value);
}
