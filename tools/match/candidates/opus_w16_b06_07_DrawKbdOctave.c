extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned char wKbdTranspose, wMsgTimer;
extern char *wMsgStrPtr;
extern char TxtOct78[], TxtOct67[], TxtOct56[], TxtOct45[], TxtOct34[];
extern void DrawString(char *text) nonbanked;

void DrawKbdOctave(void) nonbanked {
    wVramCursor = 0x99b0;
    hBgDigitPalette = 4;
    hBgPalette = 1;
    switch (wKbdTranspose) {
    case 45: DrawString(TxtOct78); break;
    case 33: DrawString(TxtOct67); break;
    case 21: DrawString(TxtOct56); break;
    case 9: DrawString(TxtOct45); break;
    case 0xfd: DrawString(TxtOct34); break;
    }
    wMsgStrPtr = 0;
    wMsgTimer = 100;
}
