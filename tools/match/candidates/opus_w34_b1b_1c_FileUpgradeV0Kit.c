extern unsigned char FileReadInstrByte(unsigned char field) nonbanked;
extern void FileWriteInstrByte(unsigned char field, unsigned char value) nonbanked;

/* Move the kit flags to field 5 and advance both sample indices by eight. */
void FileUpgradeV0Kit(void) nonbanked {
    unsigned char f2, f5, f9, t2, t9;
    f2 = FileReadInstrByte(2);
    f5 = FileReadInstrByte(5);
    f9 = FileReadInstrByte(9);
    t2 = f2 & 0x20;
    t9 = f9 & 0x20;
    f2 = (unsigned int)f2 & ~(unsigned int)0x20;
    f9 = (unsigned int)f9 & ~(unsigned int)0x20;
    f2 += 8;
    f9 += 8;
    FileWriteInstrByte(2, f2);
    FileWriteInstrByte(9, f9);
    if (t2)
        f5 |= 0x40;
    if (t9)
        f5 |= 0x20;
    FileWriteInstrByte(5, f5);
}
