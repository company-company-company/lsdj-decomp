extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;

unsigned char InstrHScanPhraseCmds(void) nonbanked {
    unsigned char *command = (unsigned char *)0xa000;
    unsigned char phrase;
    unsigned char row;
    for (phrase = 0; phrase != 0xff; phrase++) {
        for (row = 0; row < 0x10; row++) {
            if (ReadSongByte(2, (unsigned int)command) == 6) return 1;
            command++;
        }
    }
    return 0;
}
