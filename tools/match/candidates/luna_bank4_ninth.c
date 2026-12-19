/* PrelistenEditedCell: report whether the edited cell should prelisten. */

extern unsigned char wSongCol;
extern unsigned char wInstrIsKit;
extern unsigned char PhraseReadCmdValCursor(void) nonbanked;
extern unsigned char ReadInstrByte(unsigned char instrument,
                                   unsigned char field) nonbanked;

unsigned char PrelistenEditedCell(void) nonbanked {
    unsigned char command;

    if (wSongCol != 2)
        return 0;
    command = PhraseReadCmdValCursor();
    if (command > 0x40)
        return wInstrIsKit;
    if (command == 0x40)
        return 0;
    return ReadInstrByte(command, 0) == 2;
}
