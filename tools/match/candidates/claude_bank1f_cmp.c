/* Bank $1F CLEAN helper: mark tables referenced by a phrase's A commands
 * (own unit for fold_conditional_trampolines label uniqueness). */

extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void InstrHMarkTableUsed(unsigned char table) nonbanked;
void ComparePhraseToWork(unsigned char phrase) nonbanked {
    unsigned char *command = (unsigned char *)0xa000 + ((unsigned int)phrase << 4);
    unsigned char *value = (unsigned char *)0xaff0 + ((unsigned int)phrase << 4);
    unsigned char i;
    for (i = 0; i < 0x10; i++) {
        if (ReadSongByte(2, (unsigned int)command) == 1) {
            InstrHMarkTableUsed(ReadSongByte(2, (unsigned int)value));
        }
        command++;
        value++;
    }
}
