extern volatile sfr unsigned char hFxValue;
extern const unsigned char fxSteps[8];

unsigned char SndMapFxLow3(void) nonbanked {
    return fxSteps[hFxValue & 7];
}
