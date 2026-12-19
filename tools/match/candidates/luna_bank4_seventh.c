/* PhraseCellFlagC: derive the phrase-cell warning flag for the +$f0 case. */

extern unsigned char wPhrase;
extern unsigned char PhraseReadCmdVal(unsigned char phrase,
                                      unsigned char row) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;
extern unsigned char DrawInstrName(unsigned char row,
                                   unsigned char command) nonbanked;

unsigned char PhraseCellFlagC(unsigned char row) nonbanked {
    unsigned char command = PhraseReadCmdVal(wPhrase, row);
    unsigned char high = 0;
    unsigned char result = 0;
    unsigned char second;

    if (command == 0xff || command < 0x10)
        return 0;
    if (command < 0x40) {
        result = ReadInstrByte(command, 0) == 2;
        command += 0xf0;
    } else {
        command = 0x30;
        high = 1;
    }
    second = ReadInstrByte(command, 0);
    second = second == 2;
    high |= second;
    high |= !(result == second);
    high |= DrawInstrName(row, command);
    return high;
}
