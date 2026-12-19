extern unsigned char PhraseCols[];

unsigned char PhraseCheckColFD(unsigned char index) nonbanked {
    return PhraseCols[index] > 0xfd;
}

extern unsigned char InstrFieldCounts[];
extern unsigned char InstrField;

unsigned char InstrCheckFieldOption(unsigned char index) nonbanked {
    unsigned char field = InstrFieldCounts[index] - 1;
    return InstrField == field;
}
