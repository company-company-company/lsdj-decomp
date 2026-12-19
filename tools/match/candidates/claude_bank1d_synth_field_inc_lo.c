/* Bank $1D: SynthFieldIncLo. */
extern void WriteSynthParam(unsigned char field, unsigned char value) nonbanked;
extern unsigned char SynthParamAddr(unsigned char field) nonbanked;

unsigned char SynthFieldIncLo(void) nonbanked {
    unsigned char value;
    unsigned char low;

    value = SynthParamAddr(2);
    low = value & 0x0f;
    if (low != 0x0f) WriteSynthParam(2, ++value);
    return value & 0x0f;
}
