/* The song grid spans 192 rows of four channels at $b290-$b58f. */
extern void DebugTrap(void) nonbanked;
extern void SongScanSram(unsigned int src, unsigned int dst) nonbanked;

void SongCheckGlyphTables(unsigned int src, unsigned int dst) nonbanked {
    if (dst > (unsigned int)0xb58f) {
        DebugTrap();
    }
    if (src <= (unsigned int)0xb28f) {
        DebugTrap();
    }
    if (dst <= (unsigned int)0xb28f) {
        DebugTrap();
    }
    SongScanSram(src, dst);
}
