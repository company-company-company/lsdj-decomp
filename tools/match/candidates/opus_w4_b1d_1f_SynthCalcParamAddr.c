extern void DebugTrap(void) nonbanked;

unsigned int SynthCalcParamAddr(unsigned char bit) nonbanked {
    unsigned int address;

    address = (bit & 8) ? 0xbfc4 : 0xbfc5;
    if (bit >= 0x10) DebugTrap();
    return address;
}
