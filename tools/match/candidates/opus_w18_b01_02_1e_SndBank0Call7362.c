extern unsigned char wTableCmd1Val;
extern unsigned char wTableCmd2Val;
extern unsigned char Random16(void) nonbanked;
extern void SndApplyTablePitch(unsigned char value) nonbanked;

unsigned char SndBank0Call7362(unsigned char second) nonbanked {
    unsigned char value = second ? wTableCmd2Val : wTableCmd1Val;
    if ((value & 0xf0) > Random16()) {
        value &= 0x0f;
        if (second)
            value |= 0x80;
        SndApplyTablePitch(value);
        return 1;
    }
    return 0;
}
