/* Convert kit notes to kit selections, carrying the current kit through each phrase. */
extern signed char ReadInstrByte(unsigned char instrument, unsigned char field) nonbanked;
extern void ReadSongBytes(unsigned char bank, unsigned char *address, unsigned char *dest) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;
extern unsigned char wSongReadBuf[], wUsedTableMap[];

void FileUpgradeV11(void) nonbanked {
    signed char types[64];
    unsigned char instrument = 0;
    unsigned char *notes = (unsigned char *)0xa000;
    unsigned char *instruments = (unsigned char *)0xb000;
    unsigned char kit;
    unsigned char row, note;
    for (; instrument != 64; ++instrument)
        types[instrument] = ReadInstrByte(instrument, 0);
    while ((unsigned long)instruments != 0xbff0) {
        kit = 0;
        row = 0;
        ReadSongBytes(0, notes, wSongReadBuf);
        ReadSongBytes(3, instruments, wUsedTableMap);
        for (; row != 16; ++row) {
            instrument = wUsedTableMap[row];
            if (instrument == 64)
                kit = 0;
            else if (instrument < 64) {
                if (types[instrument] == 3)
                    kit = ReadInstrByte(instrument, 4);
                else
                    kit = 0;
            }
            if (kit) {
                note = wSongReadBuf[row];
                if (note) {
                    note -= 1;
                    note /= 12;
                    note -= 3;
                    while (note & 0x80) {
                        note += 1;
                        if (kit & 0xf0)
                            kit -= 16;
                    }
                    while (note) {
                        note -= 1;
                        if ((kit & 0xf0) != 0xf0)
                            kit += 16;
                    }
                    WriteSongByte(0, notes + (unsigned int)row, kit);
                }
            }
        }
        instruments += 16;
        notes += 16;
    }
}
