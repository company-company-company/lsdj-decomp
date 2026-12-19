extern volatile unsigned char rRAMB, rRAMG;
extern void disable_interrupts(void) nonbanked;
extern void enable_interrupts(void) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument, unsigned char field) nonbanked;
extern void WriteInstrByte(unsigned char instrument, unsigned char field,
                           unsigned char value) nonbanked;

void RemapCmdTableRefs(unsigned char from, unsigned char to) nonbanked {
    unsigned char *cmd = (unsigned char *)0xb680;
    unsigned char *value = (unsigned char *)0xb880;
    unsigned char instrument;

    disable_interrupts();
    rRAMG = 0x0a;
    rRAMB = 1;
    while (cmd != (unsigned char *)0xb880) {
        if (*cmd == 1 && from == *value) *value = to;
        ++cmd;
        ++value;
    }
    cmd = (unsigned char *)0xba80;
    value = (unsigned char *)0xbc80;
    while (cmd != (unsigned char *)0xbc80) {
        if (*cmd == 1 && from == *value) *value = to;
        ++cmd;
        ++value;
    }
    rRAMB = 2;
    cmd = (unsigned char *)0xa000;
    value = (unsigned char *)0xaff0;
    while (cmd != (unsigned char *)0xaff0) {
        if (*cmd == 1 && from == *value) *value = to;
        ++cmd;
        ++value;
    }
    rRAMG = 0;
    enable_interrupts();

    for (instrument = 0; instrument != 64; ++instrument) {
        if (ReadInstrByte(instrument, 6) == (from | 0x20))
            WriteInstrByte(instrument, 6, to | 0x20);
    }
}
