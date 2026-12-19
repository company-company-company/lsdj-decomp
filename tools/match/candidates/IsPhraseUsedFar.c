extern unsigned char FarCallArgByte(unsigned char bank, unsigned int address,
                                    unsigned char value) nonbanked;
extern unsigned char IsPhraseUsed(unsigned char phrase) nonbanked;

unsigned char IsPhraseUsedFar(unsigned char phrase) nonbanked {
    return FarCallArgByte(1, (unsigned int)IsPhraseUsed, phrase);
}
