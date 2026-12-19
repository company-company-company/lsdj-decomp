/* Bank-0 ReadCurInstrByte: read a field from the current instrument. */

extern unsigned char wInstrument;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;

unsigned char ReadCurInstrByte(unsigned char field) nonbanked {
    return ReadInstrByte(wInstrument, field);
}
