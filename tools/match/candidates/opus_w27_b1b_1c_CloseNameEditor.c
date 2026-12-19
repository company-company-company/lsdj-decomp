extern unsigned char wNameReturnScreen, wFileListActive, wFileCursor, hGameboyType;
extern unsigned char wRedrawPending, wNameEditIsInstr, wInstrument, wSpeechCursorRow;
extern unsigned char wNameEditBuf[], wCurrentScreen;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern const char TxtSaving[], TxtFail1B[], TxtOutOfMemory1B[], TxtOk1B[], TxtVerifyFail[];
extern void FileStopSound(void) nonbanked;
extern unsigned char ClearFileName(unsigned char slot) nonbanked;
extern void WriteInstrName(unsigned char instrument) nonbanked;
extern void RedrawScreen(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int fn) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int fn, unsigned char arg) nonbanked;
extern unsigned char FarCallArgByte(unsigned char bank, unsigned int fn, unsigned char arg) nonbanked;
extern void DrawProjTextField(unsigned char x, unsigned char y, unsigned char w, unsigned char h) nonbanked;
extern void DrawString(const char *s) nonbanked;
extern unsigned char GetNextButtons(void) nonbanked;
extern void delay(unsigned int ms) nonbanked;
extern unsigned char MulU8(unsigned char x, unsigned char y) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;

void CloseNameEditor(void) nonbanked {
    unsigned char *p;
    if (wNameReturnScreen == 13) {
        FarCall(28, (unsigned int)FileStopSound);
        wFileListActive = 0;
        DrawProjTextField(2, 6, 16, 4);
        wVramCursor = 0x98e3;
        hBgDigitPalette = 4;
        hBgPalette = 1;
        DrawString(TxtSaving);
        switch (FarCallArgByte(28, (unsigned int)ClearFileName, wFileCursor)) {
        case 0:
            wVramCursor = 0x98ec;
            DrawString(TxtFail1B);
            wVramCursor = 0x9903;
            DrawString(TxtOutOfMemory1B);
            while (GetNextButtons()) {}
            while (!GetNextButtons()) {}
            break;
        case 1:
            wVramCursor = 0x98ec;
            DrawString(TxtOk1B);
            delay(hGameboyType ? 1500 : 750);
            break;
        case 2:
            wVramCursor = 0x98ec;
            DrawString(TxtVerifyFail);
            while (GetNextButtons()) {}
            while (!GetNextButtons()) {}
            break;
        }
        wRedrawPending = 0;
    } else if (wNameEditIsInstr) {
        FarCallArg(1, (unsigned int)WriteInstrName, wInstrument);
    } else {
        p = (unsigned char *)0xbdd0 + MulU8(wSpeechCursorRow, 3);
        WriteSongByte(0, (unsigned int)p++, wNameEditBuf[0]);
        WriteSongByte(0, (unsigned int)p++, wNameEditBuf[1]);
        WriteSongByte(0, (unsigned int)p, wNameEditBuf[2]);
    }
    wCurrentScreen = wNameReturnScreen;
    FarCall(3, (unsigned int)RedrawScreen);
}
