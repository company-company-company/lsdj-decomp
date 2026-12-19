/* Bank $1D: ReadGrooveStep. */
extern unsigned char wGroove;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char ReadGrooveStep(unsigned char step) nonbanked {
    unsigned int address;

    if (step & 0xf0) DebugTrap();
    if (wGroove >= 0x20) DebugTrap();
    address = (unsigned int)0xb090 + ((unsigned int)wGroove << 4);
    return ReadSongByte(0, address + (unsigned int)step);
}
