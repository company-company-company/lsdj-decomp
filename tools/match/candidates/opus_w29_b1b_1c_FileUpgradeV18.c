extern unsigned char ReadInstrByte(unsigned char instrument, unsigned char field) nonbanked;
extern void ReadSongBytes(unsigned char bank, unsigned char *address, unsigned char *dest) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;
extern unsigned char wSongReadBuf[], wUsedTableMap[];
extern const unsigned char CompressRunTable[];

void FileUpgradeV18(void) nonbanked {
    unsigned char types[64], instrument = 0;
    unsigned char *notes = (unsigned char *)0xa000;
    unsigned char *instruments = (unsigned char *)0xb000;
    unsigned char kit, row, note, converted;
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
            else if (instrument < 64)
                kit = types[instrument] == 3;
            if (kit) {
                note = wSongReadBuf[row];
                converted = 0;
                if (note) {
                    if (note >= 32) {
                        note -= 32;
                        converted = CompressRunTable[(note & 7) + ((note & 0xf0) >> 1)];
                        if (!(note & 8))
                            converted += 60;
                    }
                    WriteSongByte(0, notes + (unsigned int)row, converted);
                }
            }
        }
        instruments += 16;
        notes += 16;
    }
}
