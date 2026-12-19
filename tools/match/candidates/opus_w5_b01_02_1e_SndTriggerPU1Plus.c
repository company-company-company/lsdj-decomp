extern sfr unsigned char hFxValue;

unsigned char SndTriggerPU1Plus(void) nonbanked {
    unsigned char value = hFxValue;
    return (value & 8) ? 15 : 0;
}
