extern const char TxtDontPanic[], TxtPleaseMailThis[], TxtDataToInfoAt[], TxtLittleSoundDj[];
extern const char TxtRomColon[], TxtStkColon[], TxtPlyColon[], TxtCvwColon[];
extern const char TxtCgb[], TxtGba[], TxtSynColon[], TxtAst[], TxtVersion[];
extern unsigned char wPlayMode, wCurrentScreen, wBootAgbId, wSyncMode, wDebugTrapped;
extern unsigned char wHelpStrBuf[20];
extern unsigned int wHelpSrcPtr, wVramCursor;
extern volatile sfr unsigned char rLCDC, rSCY, rSCX, hCurrentBank, hGameboyType;
extern sfr unsigned char hBgDigitPalette, hBgPalette;
extern void ClearBgTilemap(void) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringIndexed(unsigned char tile) nonbanked;
extern void DebugNop(void) nonbanked;
extern void UiClearBgMap(void) nonbanked;

void DrawCrashScreen(void) nonbanked {
    int i;
    unsigned char lcd;
    ClearBgTilemap();
    hBgDigitPalette = 4;
    hBgPalette = 1;
    lcd = rLCDC;
    rLCDC = lcd & 0xfd;
    wVramCursor = 0x9800;
    DrawString(TxtDontPanic);
    wVramCursor = 0x9840;
    DrawString(TxtPleaseMailThis);
    wVramCursor = 0x9860;
    DrawString(TxtDataToInfoAt);
    wVramCursor = 0x9880;
    DrawString(TxtLittleSoundDj);
    wVramCursor = 0x98c1;
    DrawString(TxtRomColon);
    DrawHexByte(hCurrentBank);
    wVramCursor = 0x9907;
    DrawString(TxtStkColon);
    DrawHexByte(wHelpSrcPtr >> 8);
    DrawHexByte(wHelpSrcPtr);
    wVramCursor = 0x9967;
    DrawString(TxtPlyColon);
    DrawByte(wPlayMode);
    wVramCursor = 0x9987;
    DrawString(TxtCvwColon);
    DrawByte(wCurrentScreen);
    if (hGameboyType) {
        wVramCursor = 0x99a7;
        DrawString(TxtCgb);
    }
    if (wBootAgbId) {
        wVramCursor = 0x99c7;
        DrawString(TxtGba);
    }
    wVramCursor = 0x9a07;
    DrawString(TxtSynColon);
    DrawByte(wSyncMode);
    if (wDebugTrapped) {
        wVramCursor = 0x9a27;
        DrawString(TxtAst);
    }
    /* Display each saved stack word high byte first. */
    for (i = 0; i < (int)(sizeof(wHelpStrBuf) / 2); ++i) {
        GetTilemapAddr(1, 8 + i);
        DrawHexByte(wHelpStrBuf[2 * i + 1]);
        DrawHexByte(wHelpStrBuf[2 * i]);
    }
    wVramCursor = 0x98c9;
    DrawStringIndexed(TxtVersion[0]);
    DrawStringIndexed(TxtVersion[1]);
    DrawStringIndexed(TxtVersion[2]);
    DrawStringIndexed(TxtVersion[3]);
    DrawStringIndexed(TxtVersion[4]);
    DrawStringIndexed(TxtVersion[5]);
    rSCX = rSCY = 0;
    DebugNop();
    UiClearBgMap();
    for (;;) {}
}

/* SDCC peephole for a signed stack word compared with a nonnegative
   byte literal. Bias the high byte to put signed values in unsigned
   order. Adding the negative biased bound then carries on >=.
   The loop body reloads DE, and the exit needs neither DE nor HL.
replace {
lda hl,%1
ld a,(hl)
xor a,#0x80
ld e,a
ld d,#0x80
dec hl
ld a,(hl)
sbc a,#%2 ; 2
ld a,e
sbc a,d
jp nc,%3
ld e,(hl)
inc hl
ld d,(hl)
} by {
lda hl,-1+%1
ld e,(hl)
inc hl
ld a,(hl)
xor a,#0x80
ld d,a
ld hl,#(0x8000-%2)
add hl,de
jp c,%3
lda hl,-1+%1
ld e,(hl)
inc hl
ld d,(hl)
}
*/
