/* Bank 04: duplicate an instrument's parameter bytes and name. */

extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;
extern void WriteInstrByte(unsigned char instrument, unsigned char field,
                           unsigned char value) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int function,
                       unsigned char value) nonbanked;
extern void CopyInstrName(void);
extern void WriteInstrName(void);

void CopyInstrBytes(unsigned char src, unsigned char dst) nonbanked {
    unsigned char field;

    for (field = 0; field < 0x10; field++)
        WriteInstrByte(dst, field, ReadInstrByte(src, field));
    FarCallArg(1, (unsigned int)CopyInstrName, src);
    FarCallArg(1, (unsigned int)WriteInstrName, dst);
}
