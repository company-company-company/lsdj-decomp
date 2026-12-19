/* Bank 3 $4000-$4014: write a byte in the current instrument. */
extern unsigned char Instrument;
extern void WriteInstrByte(unsigned char instrument, unsigned char field,
                           unsigned char value) nonbanked;

void WriteCurrentInstrByte(unsigned char field, unsigned char value) nonbanked {
    WriteInstrByte(Instrument, field, value);
}
