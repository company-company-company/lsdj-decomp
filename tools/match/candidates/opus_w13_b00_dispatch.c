extern unsigned char wCurrentScreen;
extern volatile sfr unsigned char hCurrentBank;
extern volatile unsigned char romBank;

extern unsigned char PhraseScreenEdit(void) nonbanked;
extern unsigned char DrawGrooveCursor(void) nonbanked;
extern unsigned char ChainScreenEdit(void) nonbanked;
extern unsigned char SongScreenEdit(void) nonbanked;
extern unsigned char TableHighlightCell(void) nonbanked;
extern unsigned char InstrScreenInput(void) nonbanked;
extern unsigned char NameEditorInput(void) nonbanked;
extern unsigned char WaveScreenInput(void) nonbanked;
extern unsigned char ProjectDrawField(void) nonbanked;
extern unsigned char SynthScreenInput(void) nonbanked;
extern unsigned char DrawSelectDigit(void) nonbanked;
extern unsigned char FileScreenInput(void) nonbanked;
extern unsigned char ProjectInitLatch(void) nonbanked;

#define SELECT_BANK(n) do { hCurrentBank = (n); romBank = (n); } while (0)

unsigned char DispatchScreenInput(void) nonbanked {
    switch (wCurrentScreen) {
    case 0:
        break;
    case 1:
        SELECT_BANK(0x04);
        return PhraseScreenEdit();
    case 2:
        SELECT_BANK(0x1d);
        return DrawGrooveCursor();
    case 3:
        SELECT_BANK(0x06);
        return ChainScreenEdit();
    case 4:
        SELECT_BANK(0x07);
        return SongScreenEdit();
    case 5:
        SELECT_BANK(0x05);
        return TableHighlightCell();
    case 6:
        SELECT_BANK(0x03);
        return InstrScreenInput();
    case 7:
        SELECT_BANK(0x1b);
        return NameEditorInput();
    case 8:
        SELECT_BANK(0x06);
        return WaveScreenInput();
    case 9:
        SELECT_BANK(0x1b);
        return ProjectDrawField();
    case 10:
        SELECT_BANK(0x1d);
        return SynthScreenInput();
    case 11:
        break;
    case 12:
        SELECT_BANK(0x06);
        return DrawSelectDigit();
    case 13:
        SELECT_BANK(0x1c);
        return FileScreenInput();
    case 14:
        SELECT_BANK(0x1b);
        return ProjectInitLatch();
    }
    return 0;
}
