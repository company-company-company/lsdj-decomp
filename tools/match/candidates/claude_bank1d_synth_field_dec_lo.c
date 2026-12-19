/* Bank $1D: SynthFieldDecLo. */
extern void WriteSynthParam(unsigned char field, unsigned char value) nonbanked;
extern unsigned char SynthParamAddr(unsigned char field) nonbanked;

unsigned char SynthFieldDecLo(void) nonbanked {
    unsigned char value;

    value = SynthParamAddr(2);
    if (value & 0x0f) WriteSynthParam(2, --value);
    return value & 0x0f;
}
