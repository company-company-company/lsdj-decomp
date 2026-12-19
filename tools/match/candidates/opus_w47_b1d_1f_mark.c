extern volatile unsigned char rRAMB, rRAMG;
extern unsigned char wNameEditBuf[5], wColInstrument[4];
extern void disable_interrupts(void) nonbanked;
extern void enable_interrupts(void) nonbanked;
extern void MemSet(void *dst, unsigned char value, unsigned int length) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;
extern void FarCallArg(unsigned char bank, void *address, unsigned char arg) nonbanked;
extern unsigned char FarCallArg2(unsigned char bank, void *address,
                                 unsigned char phrase, unsigned char row) nonbanked;
extern unsigned char PhraseReadCmdVal(unsigned char phrase, unsigned char row) nonbanked;
extern void WriteInstrName(unsigned char instrument) nonbanked;

unsigned char MarkInstrUsed(void) nonbanked {
    unsigned char *allocated = (unsigned char *)0xa040;
    unsigned char instrument, phrase, row;
    unsigned char freed = 0, col;
    unsigned int address;

    disable_interrupts();
    for (instrument = 0; instrument < 64; ++instrument) {
        if (ReadSongByte(1, allocated)) ++freed;
        WriteSongByte(1, allocated, 0);
        ++allocated;
    }
    for (phrase = 0; phrase < 255; ++phrase) {
        for (row = 0; row < 16; ++row) {
            instrument = FarCallArg2(4, (void *)(unsigned int)PhraseReadCmdVal, phrase, row);
            if (instrument < 64)
                WriteSongByte(1, (unsigned char *)0xa040 + (unsigned int)instrument, 1);
        }
    }
    enable_interrupts();

    allocated = (unsigned char *)0xa040;
    for (instrument = 0; instrument < 64; ++instrument) {
        disable_interrupts();
        if (!ReadSongByte(1, allocated)) {
            wNameEditBuf[0] = 0;
            wNameEditBuf[1] = 0;
            wNameEditBuf[2] = 0;
            wNameEditBuf[3] = 0;
            wNameEditBuf[4] = 0;
            FarCallArg(1, (void *)(unsigned int)WriteInstrName, instrument);
            address = instrument;
            address <<= 4;
            address |= 0xb000;
            address += 0x80;
            rRAMB = 1;
            disable_interrupts();
            rRAMG = 0x0a;
            MemSet((void *)address, 0, 16);
            rRAMG = 0;
            enable_interrupts();

            col = 4;
            do {
                if (wColInstrument[col - 1] == instrument)
                    wColInstrument[col - 1] = 0xff;
            } while ((col = col - 1) != 0);
        } else {
            --freed;
        }
        enable_interrupts();
        ++allocated;
    }
    if (freed & 0x80) freed = 0;
    return freed;
}

/* Remove an unused nonvolatile array read when the next stack load
   overwrites A. SDCC 2.2.1 compares the instrument to itself here, as
   in the ROM, so clearing any unused instrument resets all four columns.
replace {
ld a,(de)
lda hl,%1
ld a,(hl)
} by {
lda hl,%1
ld a,(hl)
}
*/
