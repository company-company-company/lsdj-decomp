extern unsigned int wVramCursor;
extern unsigned char wPhraseDedupScratch3;
extern unsigned char wPhraseDedupScratch4;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern unsigned char IsChainUsedFar(unsigned char chain) nonbanked;
extern unsigned char FindDupChain(unsigned char chain, unsigned char other) nonbanked;
extern void RemapTableRefs(unsigned char from, unsigned char to) nonbanked;

void DrawFreedChains(void) nonbanked {
    unsigned char chain;
    unsigned char other;
    for (chain = 0; chain < 0x80; chain++) {
        if (IsChainUsedFar(chain)) {
            wVramCursor = 0x98ae;
            DrawHexByte(chain);
            for (other = chain + 1; other < 0x80; other++) {
                wPhraseDedupScratch3 = IsChainUsedFar(other);
                if (wPhraseDedupScratch3) {
                    wPhraseDedupScratch4 = FindDupChain(chain, other);
                    if (wPhraseDedupScratch4) {
                        RemapTableRefs(other, chain);
                    }
                }
            }
        }
    }
    wVramCursor = 0x98ae;
    DrawString("OK");
}
