extern unsigned char wPhrase;
extern unsigned char wSongReadBuf[];
extern unsigned char wUsedTableMap[];

extern void ReadSongBytes(unsigned char bank, unsigned int address,
                          unsigned char *destination) nonbanked;

void LoadPhraseRow(void) nonbanked {
    unsigned int address;
    volatile unsigned int offset;

    offset = wPhrase;
    offset <<= 4;
    address = (unsigned int)0xa000 + offset;
    ReadSongBytes(0, address, wSongReadBuf);
    ReadSongBytes(3, (unsigned int)0xb000 + offset, wUsedTableMap);
    ReadSongBytes(2, address, (unsigned char *)0xc48d);
    ReadSongBytes(2, (unsigned int)0xaff0 + offset, (unsigned char *)0xc49d);
}
