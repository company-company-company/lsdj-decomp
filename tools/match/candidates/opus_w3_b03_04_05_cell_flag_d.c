/* PhraseCellFlagD: derive the phrase-cell warning flag for the +$10 case. */

extern unsigned char wPhrase;
extern unsigned char PhraseReadCmdVal(unsigned char phrase,
                                      unsigned char row) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;
extern unsigned char DrawInstrName(unsigned char row,
                                   unsigned char command) nonbanked;

unsigned char PhraseCellFlagD(unsigned char row) nonbanked {
    unsigned char command = PhraseReadCmdVal(wPhrase, row);
    unsigned char high = 0;
    unsigned char result;
    unsigned char second;

    if (command > 0x30)
        return 0;
    result = ReadInstrByte(command, 0) == 2;
    command += 0x10;
    if (command < 0x40) {
        second = ReadInstrByte(command, 0);
        second = second == 2;
        high |= second;
        high |= !(result == second);
    } else
        high = 1;
    high |= DrawInstrName(row, command);
    return high;
}
