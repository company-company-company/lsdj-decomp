/* Bank 07: PS/2 keyboard calibration screen. */

extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
extern unsigned char *wVramCursor;
extern unsigned char wSyncMode2;
extern unsigned char TxtKeyboardCalibration[];
extern unsigned char TxtTapDownArrowKey[];
extern unsigned char TxtOnPs2Keyboard[];
extern unsigned char TxtManyTimes[];
extern unsigned char TxtFail[];
extern unsigned char TxtOk[];
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern void UiClearBgMap(void);
extern void ClearBgTilemap(void) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;
extern void DrawStringIndexed(unsigned char index) nonbanked;
extern unsigned char KbdPollScancode(void) nonbanked;
extern unsigned char KbdReadByte(void) nonbanked;
extern void delay(unsigned int d) nonbanked;

void DrawKeyboardCalibScreen(void) nonbanked {
    FarCallPointer(1, UiClearBgMap);
    ClearBgTilemap();
    BgDigitPalette = 4;
    BgPalette = 1;
    wVramCursor = (unsigned char *)0x9800;
    DrawString(TxtKeyboardCalibration);
    wVramCursor = (unsigned char *)0x9840;
    DrawString(TxtTapDownArrowKey);
    wVramCursor = (unsigned char *)0x9860;
    DrawString(TxtOnPs2Keyboard);
    wVramCursor = (unsigned char *)0x9880;
    DrawString(TxtManyTimes);
    wVramCursor = (unsigned char *)0x98a0;

    wSyncMode2 = 4;
    do {
        if (KbdPollScancode())
            goto measure;
        DrawStringIndexed('.');
        wSyncMode2 += 4;
    } while (wSyncMode2);
    DrawString(TxtFail);
    delay(1000);
    KbdReadByte();
    return;

measure:
    while (wSyncMode2 != 1) {
        wSyncMode2--;
        DrawStringIndexed('.');
        if (!KbdPollScancode()) {
            wSyncMode2 += 10;
            break;
        }
    }
    DrawString(TxtOk);
    delay(1000);
    KbdReadByte();
}
