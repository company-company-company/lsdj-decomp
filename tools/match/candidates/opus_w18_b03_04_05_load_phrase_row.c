/* LoadPhraseRow: copy the current phrase's notes, instruments, and commands. */

extern unsigned char wPhrase;
extern unsigned char wPhraseCmd[];
extern unsigned char wPhraseValues[];
extern unsigned char wSongReadBuf[];
extern unsigned char wUsedTableMap[];
extern void ReadSongBytes(unsigned char bank, unsigned char *address,
                          unsigned char *buffer) nonbanked;

void LoadPhraseRow(void) nonbanked {
    volatile unsigned int address;
    volatile unsigned int offset = wPhrase;

    offset <<= 4;
    address = (unsigned int)0xa000 + offset;
    ReadSongBytes(0, (unsigned char *)address, wSongReadBuf);
    ReadSongBytes(3, (unsigned char *)((unsigned int)0xb000 + offset), wUsedTableMap);
    ReadSongBytes(2, (unsigned char *)address, wPhraseCmd);
    ReadSongBytes(2, (unsigned char *)((unsigned int)0xaff0 + offset), wPhraseValues);
}
