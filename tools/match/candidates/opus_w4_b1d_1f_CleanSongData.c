extern unsigned int wVramCursor;
extern void DrawString(char *text) nonbanked;
extern void DrawFormat(char *format, ...) nonbanked;
extern void DrawFreedPhrases(void) nonbanked;
extern void DrawFreedChains(void) nonbanked;
extern unsigned char InstrHCountUsedPhrases(void) nonbanked;
extern unsigned char InstrHCountUsedChains(void) nonbanked;
extern void RemapSeqChains(void) nonbanked;
extern void RebuildPhraseAllocMap(void) nonbanked;

void CleanSongData(void) nonbanked {
    unsigned char phrases = InstrHCountUsedPhrases();
    unsigned char chains = InstrHCountUsedChains();

    wVramCursor = 0x98a4;
    DrawString("DE-DUPE...");
    DrawFreedPhrases();
    DrawFreedChains();
    wVramCursor = 0x98c4;
    DrawString("FREEING:");
    wVramCursor = 0x98e4;
    DrawFormat("CHAINS....");
    RemapSeqChains();
    DrawFormat("%d", (unsigned int)(unsigned char)(chains - InstrHCountUsedChains()));
    wVramCursor = 0x9904;
    DrawFormat("PHRASES...");
    RebuildPhraseAllocMap();
    DrawFormat("%d", (unsigned int)(unsigned char)(phrases - InstrHCountUsedPhrases()));
    wVramCursor = 0x9944;
    DrawFormat("OK!");
}
