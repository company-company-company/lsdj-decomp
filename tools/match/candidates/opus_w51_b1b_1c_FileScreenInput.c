/* Dispatch file actions, confirmation choices and file-list navigation. */
extern unsigned char wButtons, wButtonsSame, wAPressEnabled;
extern unsigned char wFileLoadAltReturn, wFileListActive, wFileListAction;
extern unsigned char wFilePromptActive, wFilePromptNo, wFileEraseArmed;
extern unsigned char wFileCursor, wFileScroll, wFileField, wFileDrawIdx;
extern unsigned char wFileNameNavMode, wNameEditIsInstr, wCurrentScreen;
extern char wFileNameBuf[], wNameEditBuf[];
extern unsigned int wVramCursor;
extern unsigned char hGameboyType;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern const char TxtFileErased[], TxtEmptySlot[], TxtErasePrompt[], TxtYes1Cb[], TxtNo1Cb[];
extern void FarCall(unsigned char bank, unsigned int fn) nonbanked;
extern void StopAllPlayback(void) nonbanked;
extern void UiDrawTextHw(void) nonbanked;
extern void OpenNameEditor(void) nonbanked;
extern void RedrawScreen(void) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void EraseFile(unsigned char slot) nonbanked;
extern void DrawFileTextField(unsigned char x, unsigned char y,
                              unsigned char width, unsigned char height) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;
extern void delay(unsigned int ticks) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void ClearBgTilemap(void) nonbanked;
extern void DrawFileScreen(void) nonbanked;
extern void LoadInputSyncProps(void) nonbanked;
extern void FileValidateName(void) nonbanked;
extern void DrawFileList(void) nonbanked;
extern void FileDrawField(unsigned char value) nonbanked;
extern void FileDrawFieldChecked(unsigned char value) nonbanked;
extern unsigned char DrawBlocksUsed(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void CopyFileName(unsigned char slot) nonbanked;
extern int StrCompare(const char *a, const char *b) nonbanked;
extern unsigned char FileGetNameChar(unsigned char slot) nonbanked;
extern unsigned char FileCheckNameLen(void) nonbanked;
extern void FileMatchName(void) nonbanked;
extern void FileCopyNameToBuf(void) nonbanked;

#define SELECTED_PALETTE (hGameboyType ? 3 : 2)
#define CURRENT_SLOT ((unsigned int)0xa140)

unsigned char FileScreenInput(void) nonbanked {
    unsigned char i;
    wFileLoadAltReturn = 0;
    switch (wButtons) {
    case 0x80:
        if (!wButtonsSame)
            FarCall(2, (unsigned int)StopAllPlayback);
        break;
    case 0x50:
        wFileLoadAltReturn = 1;
        /* fall through */
    case 0x10:
        if (!wAPressEnabled)
            return 0;
        if (wFilePromptActive) {
            wFilePromptActive = 0;
            DrawTextField(6, 9, 6, 0);
            if (wFilePromptNo)
                goto cancel;
            if (!wFileEraseArmed) {
                LoadInputSyncProps();
                return 1;
            }
            EraseFile(wFileCursor);
            DrawFileTextField(2, 7, 15, 3);
            wVramCursor = 0x9903;
            DrawString(TxtFileErased);
            delay(hGameboyType ? 2000 : 1000);
            FileDrawFieldChecked(0);
            wFileListActive = 0;
            FileValidateName();
            if (hGameboyType)
                ClearBgTilemap();
            else
                FarCall(1, (unsigned int)UiDrawTextHw);
            DrawFileScreen();
            break;
        }
        if (wFileListActive) {
            FileDrawFieldChecked(2);
            switch (wFileListAction) {
            case 0:
                if (!DrawBlocksUsed())
                    LoadInputSyncProps();
                return 1;
            case 1:
                FileDrawFieldChecked(0);
                i = ReadSongByte(4, CURRENT_SLOT);
                wNameEditBuf[0] = 0;
                if (i != 0xff) {
                    CopyFileName(i);
                    if (StrCompare(TxtEmptySlot, wFileNameBuf))
                        for (i = 0; i < 9; ++i)
                            wNameEditBuf[i] = wFileNameBuf[i];
                }
                wNameEditIsInstr = 0;
                wFileListActive = 0;
                FarCall(0x1b, (unsigned int)OpenNameEditor);
                return 1;
            case 2:
                if (FileGetNameChar(wFileCursor)) {
                    wFileEraseArmed = 1;
                    hBgDigitPalette = 4;
                    hBgPalette = 1;
                    DrawFileTextField(5, 6, 9, 5);
                    wFilePromptActive = 1;
                    wFilePromptNo = 1;
                    wVramCursor = 0x98e6;
                    DrawString(TxtErasePrompt);
                    wVramCursor = 0x9926;
                    DrawString(TxtYes1Cb);
                    wVramCursor = 0x992b;
                    DrawString(TxtNo1Cb);
                    DrawTextField(11, 9, 2, SELECTED_PALETTE);
                    return 1;
                }
                return 0;
            }
            if (hGameboyType)
                ClearBgTilemap();
            wFileListActive = 0;
            DrawFileScreen();
            break;
        }
        switch (wFileField) {
        case 0:
        case 1:
        case 2:
            wFileListAction = wFileField;
            wFileListActive = 1;
            wFileNameNavMode = wFileField == 1;
            if (wFileNameNavMode != 0) {
                wFileCursor = ReadSongByte(4, CURRENT_SLOT);
                if (wFileCursor == 0xff)
                    wFileCursor = 0;
                if (wFileCursor >= 32)
                    DebugTrap();
                if (FileCheckNameLen()) {
                    FileValidateName();
                    DrawFileList();
                }
            }
            FileDrawField(2);
            FileDrawFieldChecked(SELECTED_PALETTE);
            break;
        }
        break;
    case 0x20:
        if (!wAPressEnabled)
            return 0;
        if (wFilePromptActive) {
cancel:
            wFilePromptActive = 0;
            if (hGameboyType)
                ClearBgTilemap();
            wFileListActive = 0;
            FarCall(1, (unsigned int)UiDrawTextHw);
            DrawFileScreen();
        } else if (wFileListActive) {
            FileDrawFieldChecked(0);
            wFileListActive = 0;
            FileDrawField(SELECTED_PALETTE);
        } else {
            wCurrentScreen = 9;
            FarCall(7, (unsigned int)RedrawScreen);
        }
        break;
    case 2:
        if (wButtonsSame)
            break;
        if (wFilePromptActive) {
            wFilePromptNo = 0;
            DrawTextField(6, 9, 3, SELECTED_PALETTE);
            DrawTextField(11, 9, 2, 0);
        } else if (!wFileListActive && wFileField) {
            FileDrawField(1);
            --wFileField;
            FileDrawField(SELECTED_PALETTE);
        }
        break;
    case 1:
        if (wButtonsSame)
            break;
        if (wFilePromptActive) {
            wFilePromptNo = 1;
            DrawTextField(6, 9, 3, 0);
            DrawTextField(11, 9, 2, SELECTED_PALETTE);
        } else if (!wFileListActive && (unsigned int)wFileField <= 1u) {
            FileDrawField(1);
            ++wFileField;
            FileDrawField(SELECTED_PALETTE);
        }
        break;
    case 8:
        if (!wFilePromptActive && wFileListActive && wFileCursor < wFileDrawIdx) {
            FileDrawFieldChecked(0);
            if (!wFileNameNavMode)
                ++wFileCursor;
            else
                FileMatchName();
            if (wFileCursor >= 32)
                DebugTrap();
            if (FileCheckNameLen()) {
                do {
                    ++wFileScroll;
                } while (FileCheckNameLen());
                DrawFileList();
            }
            FileDrawFieldChecked(SELECTED_PALETTE);
        }
        break;
    case 4:
        if (!wFilePromptActive && wFileListActive && wFileCursor) {
            FileDrawFieldChecked(0);
            if (!wFileNameNavMode)
                --wFileCursor;
            else
                FileCopyNameToBuf();
            if (wFileCursor >= 32)
                DebugTrap();
            if (FileCheckNameLen()) {
                do {
                    --wFileScroll;
                } while (FileCheckNameLen());
                DrawFileList();
            }
            FileDrawFieldChecked(SELECTED_PALETTE);
        }
        break;
    }
    return 1;
}
