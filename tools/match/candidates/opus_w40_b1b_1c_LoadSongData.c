/* Build the WRAM mixer from 16 copies of the bank-local fragment.
 * The two bytes between copies advance the channel and sample indices.
 * The final byte returns to the caller. */
extern const unsigned char ProjScreenGfx[];
extern void WaveMixStart(void) nonbanked;
extern void WaveMixEnd(void) nonbanked;
extern void memcpy(void *dest, const void *src, unsigned int size) nonbanked;

void LoadSongData(void) nonbanked {
    unsigned char *dest = (unsigned char *)0xd480;
    const unsigned char *src;
    unsigned char i;
    memcpy((void *)0xd000, ProjScreenGfx, 0x480);
    for (i = 0; i != 16; ++i) {
        src = (const unsigned char *)(unsigned int)WaveMixStart;
        do {
            *dest = *src;
            dest = dest + 1;
            src = src + 1;
        } while (src != (const unsigned char *)(unsigned int)WaveMixEnd);
        if (i != 15) {
            *dest++ = 0x0c;
            *dest++ = 0x1c;
        }
    }
    *dest = 0xc9;
}
