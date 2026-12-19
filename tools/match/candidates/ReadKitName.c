extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;
extern unsigned char KitIndexToBank(unsigned char kit) nonbanked;
extern unsigned char wSampleNoteString[];
extern void *memcpy(void *dest, const void *source, unsigned int count) nonbanked;

void ReadKitName(unsigned char kit) nonbanked {
    unsigned char saved = hCurrentBank;
    hCurrentBank = KitIndexToBank(kit);
    romBank = KitIndexToBank(kit);
    memcpy(wSampleNoteString, (const void *)0x4052, 6);
    wSampleNoteString[6] = 0;
    hCurrentBank = saved;
    romBank = saved;
}
