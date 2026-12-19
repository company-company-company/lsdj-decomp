extern unsigned char wSongCol;
extern void disable_interrupts(void) nonbanked;
extern void enable_interrupts(void) nonbanked;
extern void FarCallArg(unsigned char bank, void *address, unsigned char arg) nonbanked;
extern unsigned char FarCallArgByte(unsigned char bank, void *address,
                                    unsigned char arg) nonbanked;
extern void FarCallArg3(unsigned char bank, void *address, unsigned char chain,
                        unsigned char row, unsigned char value) nonbanked;
extern void FreeChain(unsigned char chain) nonbanked;
extern void UiValidateByte(unsigned char chain) nonbanked;
extern unsigned char IsChainUsed(unsigned char chain) nonbanked;
extern unsigned char ReadSeqByte(unsigned char col, unsigned char row) nonbanked;
extern void WriteChainPhrase(unsigned char chain, unsigned char row, unsigned char phrase) nonbanked;
extern void ChainReadChainCell(unsigned char chain, unsigned char row, unsigned char transpose) nonbanked;

void RemapSeqChains(void) nonbanked {
    unsigned char row, chain, saved = wSongCol;

    disable_interrupts();
    for (chain = 0; chain < 128; ++chain)
        FarCallArg(1, (void *)(unsigned int)FreeChain, chain);
    enable_interrupts();

    disable_interrupts();
    for (wSongCol = 0; wSongCol < 4; ++wSongCol) {
        for (row = 0; row != 192; ++row) {
            chain = ReadSeqByte(wSongCol, row);
            if (!(chain & 0x80))
                FarCallArg(1, (void *)(unsigned int)UiValidateByte, chain);
        }
    }
    wSongCol = saved;
    enable_interrupts();

    disable_interrupts();
    for (chain = 0; chain < 128; ++chain) {
        if (!FarCallArgByte(1, (void *)(unsigned int)IsChainUsed, chain)) {
            for (row = 0; row < 16; ++row) {
                WriteChainPhrase(chain, row, 0xff);
                FarCallArg3(6, (void *)(unsigned int)ChainReadChainCell, chain, row, 0);
            }
        }
    }
    enable_interrupts();
}

/* The masked return value is still in A after updating the local.
   Test it directly, preserving both the stored byte and the flags.
replace {
and a,#%1
dec hl
dec hl
ld (hl),a
xor a,a
or a,(hl)
} by {
and a,#%1
dec hl
dec hl
ld (hl),a
or a,a
}
*/
