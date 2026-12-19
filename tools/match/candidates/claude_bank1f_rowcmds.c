/* Bank $1F CLEAN helper: mark tables referenced by a table row's A commands
 * (own unit for fold_conditional_trampolines label uniqueness). */

extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void InstrHMarkTableUsed(unsigned char table) nonbanked;

void ReadTableRowCmds(unsigned char table) nonbanked {
    unsigned char *command1 = (unsigned char *)0xb680 + ((unsigned int)table << 4);
    unsigned char *value1 = (unsigned char *)0xb880 + ((unsigned int)table << 4);
    unsigned char *command2 = (unsigned char *)0xba80 + ((unsigned int)table << 4);
    unsigned char *value2 = (unsigned char *)0xbc80 + ((unsigned int)table << 4);
    unsigned char i;
    for (i = 0; i < 0x10; i++) {
        if (ReadSongByte(1, (unsigned int)command1) == 1) {
            InstrHMarkTableUsed(ReadSongByte(1, (unsigned int)value1));
        }
        if (ReadSongByte(1, (unsigned int)command2) == 1) {
            InstrHMarkTableUsed(ReadSongByte(1, (unsigned int)value2));
        }
        command1++;
        value1++;
        command2++;
        value2++;
    }
}
