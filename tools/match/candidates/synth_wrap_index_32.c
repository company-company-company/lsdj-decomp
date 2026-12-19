unsigned char SynthWrapIndex32(unsigned char index) nonbanked {
    return (unsigned char)(index + 1) & (unsigned char)0x1f;
}
