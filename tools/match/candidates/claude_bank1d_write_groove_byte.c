/* Bank $1D: WriteGrooveByte. */
extern unsigned char wGroove;
extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void WriteGrooveByte(unsigned char step, unsigned char value) nonbanked {
    unsigned int address;

    if (step & 0xf0) DebugTrap();
    if (wGroove >= 0x20) DebugTrap();
    address = (unsigned int)0xb090 + ((unsigned int)wGroove << 4);
    WriteSongByte(0, address + (unsigned int)step, value);
}
