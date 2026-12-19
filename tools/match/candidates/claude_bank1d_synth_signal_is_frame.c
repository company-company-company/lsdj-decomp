/* Bank $1D: SynthSignalIsFrame. */
extern unsigned char SynthParamAddr(unsigned char field) nonbanked;

unsigned char SynthSignalIsFrame(void) nonbanked {
    return SynthParamAddr(0) == 3;
}
