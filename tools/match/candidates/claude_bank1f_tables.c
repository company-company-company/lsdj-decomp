/* Bank $1F table-slot helpers built on InstrHReadTableRow / ClearTableRow. */

extern void DebugTrap(void) nonbanked;
extern unsigned char InstrHReadTableRow(unsigned char bank,
                                        unsigned int address) nonbanked;
extern void ClearTableRow(unsigned char bank, unsigned char *address) nonbanked;

unsigned char IsTableFree(unsigned int table) nonbanked {
    unsigned int envelope;
    table <<= 4;
    envelope = (unsigned int)0xb480 + table;
    if (!InstrHReadTableRow(1, envelope)) return 0;
    if (!InstrHReadTableRow(1, (unsigned int)0xb680 + table)) return 0;
    if (!InstrHReadTableRow(1, (unsigned int)0xba80 + table)) return 0;
    return InstrHReadTableRow(0, (unsigned int)0xb690 + table);
}

void ClearTable(unsigned char table) nonbanked {
    unsigned int offset = (unsigned int)table << 4;
    unsigned char *transpose;
    unsigned char *command1;
    unsigned char *value1;
    unsigned char *command2;
    unsigned char *volume;
    unsigned char *value2;
    if (table >= 0x20) DebugTrap();
    transpose = (unsigned char *)0xb680 + offset;
    command1 = (unsigned char *)0xb880 + offset;
    value1 = (unsigned char *)0xba80 + offset;
    command2 = (unsigned char *)0xbc80 + offset;
    volume = (unsigned char *)0xb480 + offset;
    value2 = (unsigned char *)0xb690 + offset;
    ClearTableRow(1, transpose);
    ClearTableRow(1, command1);
    ClearTableRow(1, value1);
    ClearTableRow(1, command2);
    ClearTableRow(1, volume);
    ClearTableRow(0, value2);
}
