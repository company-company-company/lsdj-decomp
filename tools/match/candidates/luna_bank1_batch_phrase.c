extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void DebugTrap(void) nonbanked;

unsigned char IsPhraseUsed(unsigned char phrase) nonbanked {
    unsigned char *pointer;
    if (phrase == 0xff) DebugTrap();
    pointer = (unsigned char *)0xbe82 + (phrase >> 3);
    phrase &= 7;
    return ReadSongByte(1, pointer) & (1u << phrase);
}
