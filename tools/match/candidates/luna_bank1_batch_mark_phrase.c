extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;
extern void DebugTrap(void) nonbanked;

void MarkPhraseUsed(unsigned char phrase) nonbanked {
    unsigned char *pointer;
    if (phrase == 0xff) DebugTrap();
    pointer = (unsigned char *)0xbe82 + (phrase >> 3);
    phrase &= 7;
    WriteSongByte(1, (unsigned int)pointer,
                  ReadSongByte(1, (unsigned int)pointer) | (1u << phrase));
}
