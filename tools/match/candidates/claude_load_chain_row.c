/*
 * LoadChainRow (bank 6, CPU $58fb-$5946, ROM $198fb, 76 bytes).
 *
 * Verified exact-C reconstruction: byte-identical to the reference ROM under
 * the project's native GBDK 2.95 / SDCC 2.2.1 pipeline with the existing
 * general options (--nogcse, tools/match/screen.peep,
 * fold_conditional_trampolines). tools/match/diagnose.py reports 76/76 bytes,
 * 0 instruction groups.
 *
 * Semantics preserved verbatim from the earlier untracked draft
 * tools/match/candidates/luna_bank6_wave_o.c (Luna bank6 "wave-o"
 * investigation). This file only gives that already-matching source a unique
 * name for manifest acceptance; the recovered C is not claimed as newly
 * invented here.
 */
extern unsigned char wChain;
extern unsigned char wSongReadBuf[0x20];
extern unsigned char wUsedTableMap[0x20];
extern void ReadSongBytes(unsigned char bank, unsigned char *address,
                          unsigned char *destination) nonbanked;

void LoadChainRow(void) nonbanked {
    unsigned char *phraseAddress;
    unsigned char *usedAddress;

    phraseAddress = (unsigned char *)0xa080 + ((unsigned int)wChain << 4);
    usedAddress = (unsigned char *)0xa880 +
                  ((unsigned int)wChain << 4);
    ReadSongBytes(1, phraseAddress, wSongReadBuf);
    ReadSongBytes(1, usedAddress, wUsedTableMap);
}
