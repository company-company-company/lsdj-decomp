/* Bank 1C $57BB: screen 13: draw the file (load/save/erase) browser. */
extern unsigned char wTopBarStr[];
extern unsigned char wShadowDigitPal, wShadowPal;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned int wVramCursor;
extern unsigned char wFileListActive, wFsCheckResult;
extern unsigned char hGameboyType;
extern const char FileActionNames[], TxtSave[], TxtErase[];
extern const char TxtBlocksUsed[], TxtBlocks3F[], TxtBlocksBF[];
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawTopBar(void);
extern unsigned int StringLength(const char *text) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void DrawFormat(const char *format, unsigned int value) nonbanked;
extern void DrawFileList(void) nonbanked;
extern void FileDrawField(unsigned char palette) nonbanked;
extern void FileDrawFieldChecked(unsigned char palette) nonbanked;
extern unsigned char FileListSlots(void) nonbanked;

void DrawFileScreen(void) nonbanked {
    unsigned char column;
    FarCall(1, (unsigned int)DrawTopBar);
    for (column = StringLength(wTopBarStr); column != 12; column++)
        DrawStringTile20();
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    wVramCursor = 0x9840;
    DrawString(FileActionNames);
    wVramCursor = 0x9845;
    DrawString(TxtSave);
    wVramCursor = 0x984a;
    DrawString(TxtErase);
    DrawFileList();
    if (wFileListActive)
        FileDrawFieldChecked(hGameboyType ? 3 : 2);
    else
        FileDrawField(hGameboyType ? 3 : 2);
    wVramCursor = 0x9a20;
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawFormat(TxtBlocksUsed, FileListSlots());
    DrawString(wFsCheckResult ? TxtBlocks3F : TxtBlocksBF);
}
