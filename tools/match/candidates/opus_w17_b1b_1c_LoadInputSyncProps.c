extern unsigned char wFileCursor, wFileFirstChar, wFileSramProps[4];
extern unsigned char wRedrawPending, wFileLoadAltReturn, wCurrentScreen;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern const char TxtLoading[], TxtLoadFail[];
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;
extern void FileStopSound(void) nonbanked;
extern unsigned char FileGetNameChar(unsigned char slot) nonbanked;
extern void DrawFileTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char height) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern unsigned char FileLoadSlotInfo(unsigned char slot, unsigned char verify) nonbanked;
extern unsigned char GetNextButtons(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int fn) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int fn, unsigned char arg) nonbanked;
extern void RedrawScreen(void) nonbanked;
extern void UiClearSram(void) nonbanked;
extern void LoadProjectSettings(unsigned char arg) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void LoadFileListState(void) nonbanked;
extern void MigrateTempoProps(void) nonbanked;

/* Restore the current project's input and sync preferences after loading a slot. */
void LoadInputSyncProps(void) nonbanked {
    unsigned char propBB = ReadSongByte(1, (unsigned int)0xbfbb);
    unsigned char propBA = ReadSongByte(1, (unsigned int)0xbfba);
    unsigned char propBD = ReadSongByte(1, (unsigned int)0xbfbd);
    unsigned char propBF = ReadSongByte(1, (unsigned int)0xbfbf);

    FileStopSound();
    if ((wFileFirstChar = FileGetNameChar(wFileCursor))) {
        DrawFileTextField(1, 6, 17, 3);
        wVramCursor = 0x98e2;
        hBgDigitPalette = 4;
        hBgPalette = 1;
        DrawString(TxtLoading);
        DrawByte(wFileFirstChar);
        wFileSramProps[0] = ReadSongByte(1, (unsigned int)0xbfb6);
        wFileSramProps[1] = ReadSongByte(1, (unsigned int)0xbfb7);
        wFileSramProps[2] = ReadSongByte(1, (unsigned int)0xbfb8);
        wFileSramProps[3] = ReadSongByte(1, (unsigned int)0xbfb9);
        if (!FileLoadSlotInfo(wFileCursor, 0)) {
            wVramCursor = 0x98ec;
            DrawString(TxtLoadFail);
            while (GetNextButtons()) {}
            while (!GetNextButtons()) {}
            while (GetNextButtons()) {}
            wRedrawPending = 0;
            FarCall(1, (unsigned int)RedrawScreen);
            return;
        }
        WriteSongByte(1, (unsigned int)0xbfb6, wFileSramProps[0]);
        WriteSongByte(1, (unsigned int)0xbfb7, wFileSramProps[1]);
        WriteSongByte(1, (unsigned int)0xbfb8, wFileSramProps[2]);
        WriteSongByte(1, (unsigned int)0xbfb9, wFileSramProps[3]);
    } else {
        FarCall(1, (unsigned int)UiClearSram);
        WriteSongByte(4, (unsigned int)0xa100 + wFileCursor, 0);
    }
    WriteSongByte(1, (unsigned int)0xbfba, propBA);
    WriteSongByte(1, (unsigned int)0xbfbb, propBB);
    WriteSongByte(1, (unsigned int)0xbfbd, propBD);
    WriteSongByte(1, (unsigned int)0xbfbf, propBF);
    if (wFileCursor >= 32 && wFileCursor != 0xff)
        DebugTrap();
    WriteSongByte(4, (unsigned int)0xa140, wFileCursor);
    WriteSongByte(1, (unsigned int)0xbfc1, ' ');
    LoadFileListState();
    MigrateTempoProps();
    FarCallArg(1, (unsigned int)LoadProjectSettings, 1);
    if (wFileLoadAltReturn)
        wCurrentScreen = 13;
    FarCall(1, (unsigned int)RedrawScreen);
    wRedrawPending = 0;
}
