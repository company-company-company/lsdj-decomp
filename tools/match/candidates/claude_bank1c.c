/* Bank 1C: file screen, song upgrade and compression helpers. */
extern unsigned char wFileInstrIdx;
extern unsigned char ReadInstrByte(unsigned char instr, unsigned char field) nonbanked;
extern void WriteInstrByte(unsigned char instr, unsigned char field, unsigned char value) nonbanked;


/* $60CC: read field of the instrument currently being iterated. */
unsigned char FileReadInstrByte(unsigned char field) nonbanked {
    return ReadInstrByte(wFileInstrIdx, field);
}

/* $60E0: write field of the instrument currently being iterated. */
void FileWriteInstrByte(unsigned char field, unsigned char value) nonbanked {
    WriteInstrByte(wFileInstrIdx, field, value);
}
