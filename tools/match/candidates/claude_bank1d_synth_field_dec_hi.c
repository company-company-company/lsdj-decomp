/* Bank $1D: SynthFieldDecHi. */
extern void WriteSynthParam(unsigned char field, unsigned char value) nonbanked;
extern unsigned char SynthParamAddr(unsigned char field) nonbanked;

unsigned char SynthFieldDecHi(void) nonbanked {
    unsigned char value;

    value = SynthParamAddr(2);
    if (value & 0xf0) {
        value += 0xf0;
        WriteSynthParam(2, value);
    }
    return value >> 4;
}
