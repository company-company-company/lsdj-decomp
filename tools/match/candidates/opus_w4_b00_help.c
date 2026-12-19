extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;
extern void DrawHelpScreen(void) nonbanked;

void DrawDispatch_Help(void) nonbanked {
    hCurrentBank = 0x1b;
    romBank = 0x1b;
    DrawHelpScreen();
}
