extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;

unsigned char InstrHScanTableCmds(void) nonbanked {
    unsigned char *command1 = (unsigned char *)0xb680;
    unsigned char *command2 = (unsigned char *)0xba80;
    unsigned char table;
    unsigned char row;
    for (table = 0; table < 0x20; table++) {
        for (row = 0; row < 0x10; row++) {
            if (ReadSongByte(1, (unsigned int)command1) == 6) return 1;
            if (ReadSongByte(1, (unsigned int)command2) == 6) return 1;
            command1++;
            command2++;
        }
    }
    return 0;
}
