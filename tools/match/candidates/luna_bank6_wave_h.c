extern unsigned char wChainRow;
extern unsigned char wChain;
extern unsigned char wPhrase;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern unsigned char FarCallArg2(unsigned char bank,
                                 unsigned int function,
                                 unsigned char chain,
                                 unsigned char row) nonbanked;

unsigned char ChainLoadCursorPhrase(void) nonbanked {
    unsigned char row = wChainRow;
    for (;;) {
        unsigned char phrase = FarCallArg2(2, (unsigned int)SndGetChainPhrase,
                                           wChain, row);
        if (phrase != 0xff) {
            wPhrase = phrase;
            wChainRow = row;
            return 1;
        }
        if (!row)
            return 0;
        --row;
    }
}
