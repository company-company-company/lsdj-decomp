#define PHRASE_USAGE_MAP ((unsigned char *)0xbe82) /* Song SRAM bank 1 */

extern unsigned char wColPhrase[], wSongCol;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void MarkPhraseUsed(unsigned char phrase) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void ShowOutOfMemory(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;

unsigned char AllocNextFreePhrase(void) nonbanked {
    unsigned char phrase;
    unsigned char *used;
    unsigned char start = wColPhrase[wSongCol];
    if (start == 0xff)
        start = 0;
    phrase = start;
    do {
        used = PHRASE_USAGE_MAP + (phrase >> 3);
        if (!(ReadSongByte(1, (unsigned int)used) & ((unsigned char)1 << (phrase & 7)))) {
            MarkPhraseUsed(phrase);
            if (phrase == 0xff)
                DebugTrap();
            return phrase;
        }
        if (++phrase == 0xff)
            phrase = 0;
    } while (phrase != start);
    FarCall(1, (unsigned int)ShowOutOfMemory);
    return 0xff;
}
