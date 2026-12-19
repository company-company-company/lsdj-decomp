/* Bank $1D: SynthFieldIncHi. */
extern void WriteSynthParam(unsigned char field, unsigned char value) nonbanked;
extern unsigned char SynthParamAddr(unsigned char field) nonbanked;

unsigned char SynthFieldIncHi(void) nonbanked {
    unsigned char value;
    unsigned char high;

    value = SynthParamAddr(2);
    high = value & 0xf0;
    if (high != 0xf0) {
        value += 0x10;
        WriteSynthParam(2, value);
    }
    return value >> 4;
}
