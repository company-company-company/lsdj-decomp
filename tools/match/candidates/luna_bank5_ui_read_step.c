extern unsigned char Table;
extern unsigned char wSongReadBuf[16];
extern unsigned char wUsedTableMap[32];
extern void ReadSongBytes(unsigned char bank, unsigned char *address,
                          unsigned char *destination) nonbanked;

void ReadTableStep(void) nonbanked {
    unsigned int offset;
    unsigned char *envelope;
    unsigned char *transpose;
    unsigned char *command1;
    unsigned char *command2;
    unsigned char *value1;
    unsigned char *command3;

    offset = (unsigned int)(Table & 0x1f) << 4;
    envelope = (unsigned char *)0xb690 + offset;
    transpose = (unsigned char *)0xb480 + offset;
    command1 = (unsigned char *)0xb680 + offset;
    command2 = (unsigned char *)0xba80 + offset;
    value1 = (unsigned char *)0xb880 + offset;
    command3 = (unsigned char *)0xbc80 + offset;
    ReadSongBytes(0, envelope, wSongReadBuf);
    ReadSongBytes(1, transpose, wUsedTableMap);
    ReadSongBytes(1, command1, (unsigned char *)0xc48d);
    ReadSongBytes(1, value1, (unsigned char *)0xc49d);
    ReadSongBytes(1, command2, (unsigned char *)0xc4ad);
    ReadSongBytes(1, command3, (unsigned char *)0xc4bd);
}
