/* Bank 1C $60F5: instrument iteration for song-format upgrades. */
extern unsigned char FileReadInstrByte(unsigned char field) nonbanked;
extern unsigned char wFileInstrIdx;

typedef void (*InstrCallback)(void) nonbanked;

/* $60F5: invoke callback for every instrument whose type byte == type. */
void FileForEachInstrType(unsigned char type, InstrCallback callback) nonbanked {
    for (wFileInstrIdx = 0; wFileInstrIdx < 0x40; wFileInstrIdx++) {
        if (FileReadInstrByte(0) == type)
            (*callback)();
    }
}

