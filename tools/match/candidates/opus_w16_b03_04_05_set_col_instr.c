/* SetColInstrument: remember the instrument used in the current song column. */

extern unsigned char wSongCol;
extern unsigned char wColInstrument[];
extern unsigned char wInstrIsKit;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void SetColInstrument(unsigned char instrument) nonbanked {
    if (wSongCol >= 4)
        DebugTrap();
    if (instrument <= 0x40) {
        wColInstrument[wSongCol] = instrument;
        if (wSongCol == 2) {
            wInstrIsKit = !(instrument == 0x40);
            if (wInstrIsKit != 0)
                wInstrIsKit = ReadInstrByte(instrument, 0) == 2;
        }
        WriteSongByte(1, (unsigned int)0xbfc6 + wSongCol, instrument);
    }
}
