/* Banks 01 + 1B: core UI / project screen helpers (LSDJ 9.4.2). */

extern void CopySong16(unsigned char bank, unsigned char *source, unsigned char *destination) nonbanked;

/* Copy table `source` to `destination`: one 16-byte row from each of the
   table's SRAM regions (the last one from bank 0). */
void CopyTableData(unsigned char source, unsigned char destination) nonbanked {
    unsigned int from = (unsigned int)source << 4;
    unsigned int to = (unsigned int)destination << 4;
    unsigned char *fromA = (unsigned char *)0xb680 + from;
    unsigned char *fromB = (unsigned char *)0xb880 + from;
    unsigned char *fromC = (unsigned char *)0xba80 + from;
    unsigned char *fromD = (unsigned char *)0xbc80 + from;
    unsigned char *fromE = (unsigned char *)0xb480 + from;
    unsigned char *fromF = (unsigned char *)0xb690 + from;
    unsigned char *toA = (unsigned char *)0xb680 + to;
    unsigned char *toB = (unsigned char *)0xb880 + to;
    unsigned char *toC = (unsigned char *)0xba80 + to;
    unsigned char *toD = (unsigned char *)0xbc80 + to;
    unsigned char *toE = (unsigned char *)0xb480 + to;
    unsigned char *toF = (unsigned char *)0xb690 + to;
    CopySong16(1, fromA, toA);
    CopySong16(1, fromB, toB);
    CopySong16(1, fromC, toC);
    CopySong16(1, fromD, toD);
    CopySong16(1, fromE, toE);
    CopySong16(0, fromF, toF);
}
