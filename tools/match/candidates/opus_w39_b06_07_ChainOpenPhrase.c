/* Bank 06 chain screen: deep-clone the phrase under the cursor into a
 * freshly allocated phrase and store it in the chain row. */

extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned char wChain, wChainRow, wSongCol;
extern unsigned char wSelectDigitPal, wSelectPal;
extern unsigned char wColPhrase[4];

/* Pointer and word spellings share the bank-call ABI. */
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*address)(void)) nonbanked;
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
/* The chain row is 0..15. A signed byte parameter keeps its ABI and
 * makes SDCC stage the row before allocating the function address. */
extern unsigned char FarCallArg2(unsigned char bank, unsigned int address,
                                 unsigned char first, signed char second) nonbanked;
extern void FarCallArg3(unsigned char bank, unsigned int address, unsigned char first,
                        unsigned char second, unsigned char third) nonbanked;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern void RestoreSelectionState(void);
extern unsigned char AllocNextFreePhrase(void) nonbanked;
extern void WriteChainPhrase(unsigned char chain, unsigned char row,
                             unsigned char phrase) nonbanked;
extern void ShowOutOfMemory(void);
extern void ClonePhraseAtCursor(unsigned char source, unsigned char destination) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;

void ChainOpenPhrase(void) nonbanked {
    unsigned char phrase;
    unsigned char clone;

    phrase = FarCallArg2(2, (unsigned int)SndGetChainPhrase, wChain, wChainRow);
    FarCallPointer(5, RestoreSelectionState);
    if (phrase == 0xff)
        return;
    wColPhrase[wSongCol] = phrase;
    clone = FarCallByte(1, (unsigned int)AllocNextFreePhrase);
    if (clone != 0xff) {
        ClonePhraseAtCursor(phrase, clone);
        FarCallArg3(0x1f, (unsigned int)WriteChainPhrase, wChain, wChainRow, clone);
        GetTilemapAddr(2, wChainRow + 2);
        hBgDigitPalette = wSelectDigitPal;
        hBgPalette = wSelectPal;
        DrawHexByte(clone);
    } else {
        FarCall(1, (unsigned int)ShowOutOfMemory);
    }
}
