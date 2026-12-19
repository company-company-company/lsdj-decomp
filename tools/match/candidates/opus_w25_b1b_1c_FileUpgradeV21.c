extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

void FileUpgradeV21(void) nonbanked {
    unsigned char value;
    unsigned char *field;
    unsigned char *synth;
    for (synth = (unsigned char *)0xbeb2; synth != (unsigned char *)0xbfb2; synth += 0x10) {
        field = synth + 4;
        value = ReadSongByte(1, field);
        if (value)
            WriteSongByte(1, field, 3);
    }
}
