extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;

void EraseFileName(unsigned char slot) nonbanked {
    unsigned int p;
    unsigned char owner;
    for (p = (unsigned int)0xa000 + (unsigned int)(unsigned char)(slot << 3);
         p != (unsigned int)0xa0f8; ++p)
        WriteSongByte(4, p, ReadSongByte(4, p + 8));
    WriteSongByte(4, (unsigned int)0xa0f8, 0);
    for (p = (unsigned int)0xa100 + slot; p != (unsigned int)0xa11f; ++p)
        WriteSongByte(4, p, ReadSongByte(4, p + 1));
    for (p = (unsigned int)0xa141; p != 0xa200; ++p) {
        owner = ReadSongByte(4, p);
        if (owner < 32 && slot < owner)
            WriteSongByte(4, p, --owner);
    }
}
