extern unsigned char FarCallArg2(unsigned char bank, unsigned int address,
                                 unsigned char first, unsigned char second) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address,
                       unsigned char value) nonbanked;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern void MarkPhraseUsed(unsigned char phrase) nonbanked;

void MarkChainPhrasesUsed(unsigned char chain) nonbanked {
    unsigned char row;
    unsigned char phrase;
    for (row = 0; row < 0x10; row++) {
        phrase = FarCallArg2(2, (unsigned int)SndGetChainPhrase, chain, row);
        if (phrase != 0xff) {
            FarCallArg(1, (unsigned int)MarkPhraseUsed, phrase);
        }
    }
}
