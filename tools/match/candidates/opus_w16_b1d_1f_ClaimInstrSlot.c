/* Bank $1F instrument-slot allocation: claim a free instrument and seed it
 * from the default template for the current song column. */

extern unsigned char wSongCol;

extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address,
                          unsigned char value) nonbanked;
extern void WriteInstrByte(unsigned char instrument, unsigned char field,
                           unsigned char value) nonbanked;

extern const unsigned char DefaultInstrument[];
extern const unsigned char DefaultWaveInstrument[];
extern const unsigned char DefaultKitInstrument[];

unsigned char ClaimInstrSlot(unsigned char instrument) nonbanked {
    const unsigned char *template;
    unsigned int length;
    unsigned int field;
    unsigned char *allocated;

    if (instrument >= 0x40) DebugTrap();
    allocated = (unsigned char *)0xa040 + (unsigned int)instrument;
    if (ReadSongByte(1, allocated)) return 0;
    WriteSongByte(1, allocated, 1);
    switch (wSongCol) {
    case 2:
        template = DefaultKitInstrument;
        length = 0x0e;
        break;
    case 3:
        template = DefaultWaveInstrument;
        length = 0x0b;
        break;
    default:
        template = DefaultInstrument;
        length = 0x0b;
        break;
    }
    for (field = 0; field != length; field++) {
        WriteInstrByte(instrument, field, template[field]);
    }
    return 1;
}
