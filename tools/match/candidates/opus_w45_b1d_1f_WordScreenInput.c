extern unsigned char wButtons;
extern unsigned char wAPressEnabled;
extern unsigned char wSpeechCursorRow;
extern unsigned char wNameEditBuf[];
extern unsigned char wNameEditIsInstr;
extern unsigned char wButtonsSame;
extern char TxtCopiedWord[];
extern char TxtCutWord[];
extern unsigned char wClipboardType;
extern unsigned char wCursorMode;
extern volatile sfr unsigned char hBgDigitPalette;
extern unsigned char wSelectDigitPal;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char wSelectPal;
extern char TxtPastedWord[];
extern unsigned char wBHeld;
extern void OpenNameEditor(void) nonbanked;
extern void MapMoveDown(void) nonbanked;
extern void MapMoveUp(void) nonbanked;
extern void MapMoveRight(void) nonbanked;
extern void MapMoveLeft(void) nonbanked;
extern void InstrScreenRefresh(void) nonbanked;
extern void InstrAdjustNumber(void) nonbanked;
extern void StopAllPlayback(void) nonbanked;
extern void StopPlayback(void) nonbanked;
extern unsigned char MulU8(unsigned char a, unsigned char b) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void FarCall(unsigned char bank, void (*function)(void)) nonbanked;
extern void InstrHDrawParamField(void) nonbanked;
extern void DrawInstrParamField(void) nonbanked;
extern void RedrawScreenFar1F(void) nonbanked;
extern void ShowMessage(char *message) nonbanked;
extern void GetScreenScratchCell(unsigned char x, unsigned char y, unsigned char value) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern unsigned char InstrHGetParamPlus4(void) nonbanked;
extern void DrawStringIndexed(signed char ch) nonbanked;
extern void DebugTrap(void) nonbanked;
extern unsigned char GetScreenScratchCell2(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringTile20(void) nonbanked;

unsigned char WordScreenInput(void) nonbanked {
    unsigned char *ptr;
    unsigned char i, ch;

    switch (wButtons) {
    case 0x10:
        if (!wAPressEnabled) return 0;
        ptr = (unsigned char *)0xbdd0 + (unsigned int)MulU8(wSpeechCursorRow, 3);
        wNameEditBuf[0] = ReadSongByte(0, ptr++);
        wNameEditBuf[1] = ReadSongByte(0, ptr++);
        wNameEditBuf[2] = ReadSongByte(0, ptr);
        wNameEditBuf[3] = 0;
        wNameEditBuf[4] = 0;
        wNameEditIsInstr = 0;
        FarCall(27, (void (*)(void))(unsigned int)OpenNameEditor);
        return 1;
    case 4:
        if (!wSpeechCursorRow) return 0;
        InstrHDrawParamField();
        --wSpeechCursorRow;
        DrawInstrParamField();
        return 1;
    case 8:
        if (wSpeechCursorRow == 13) return 0;
        InstrHDrawParamField();
        ++wSpeechCursorRow;
        DrawInstrParamField();
        return 1;
    case 0x48:
        if (wButtonsSame) break;
        FarCall(5, MapMoveDown);
        RedrawScreenFar1F();
        return 1;
    case 0x44:
        if (wButtonsSame) break;
        FarCall(5, MapMoveUp);
        RedrawScreenFar1F();
        return 1;
    case 0x41:
        if (wButtonsSame) break;
        FarCall(5, MapMoveRight);
        RedrawScreenFar1F();
        return 1;
    case 0x42:
        if (wButtonsSame) break;
        FarCall(5, MapMoveLeft);
        RedrawScreenFar1F();
        return 1;
    case 0x30:
    case 0x60:
        if (!wAPressEnabled) return 0;
        if (wButtons == 0x60) ShowMessage(TxtCopiedWord);
        else ShowMessage(TxtCutWord);
        wClipboardType = 11;
        wCursorMode = 2;
        ptr = (unsigned char *)0xb890 + ((unsigned int)wSpeechCursorRow << 5);
        for (i = 0; i < 16; ++i) {
            GetScreenScratchCell(0, i, ReadSongByte(0, ptr));
            if (wButtons == 0x30) WriteSongByte(0, ptr, 0);
            ptr++;
            GetScreenScratchCell(1, i, ReadSongByte(0, ptr));
            if (wButtons == 0x30) WriteSongByte(0, ptr, 0);
            ptr++;
        }
        ptr = (unsigned char *)0xbdd0 + (unsigned int)wSpeechCursorRow * 3;
        for (i = 0; i < 3; ++i) {
            GetScreenScratchCell(2, i, ReadSongByte(0, ptr));
            ptr++;
        }
        if (wButtons == 0x30) {
            GetTilemapAddr(0, InstrHGetParamPlus4());
            hBgDigitPalette = wSelectDigitPal;
            hBgPalette = wSelectPal;
            ptr -= 3;
            WriteSongByte(0, ptr++, 'W');
            DrawStringIndexed('W');
            WriteSongByte(0, ptr++, '-');
            DrawStringIndexed('-');
            i = wSpeechCursorRow;
            i += wSpeechCursorRow < 10 ? '0' : 'A' - 10;
            WriteSongByte(0, ptr, i);
            DrawStringIndexed(i);
        }
        return 1;
    case 0x50:
        if (!wAPressEnabled) return 0;
        if (wClipboardType != 11) return 0;
        ShowMessage(TxtPastedWord);
        ptr = (unsigned char *)0xb890 + ((unsigned int)wSpeechCursorRow << 5);
        for (i = 0; i < 16; ++i) {
            if (ptr >= (unsigned char *)0xbdd0) DebugTrap();
            WriteSongByte(0, ptr++, GetScreenScratchCell2(0, i));
            if (ptr >= (unsigned char *)0xbdd0) DebugTrap();
            WriteSongByte(0, ptr++, GetScreenScratchCell2(1, i));
        }
        ptr = (unsigned char *)0xbdd0 + (unsigned int)wSpeechCursorRow * 3;
        hBgDigitPalette = wSelectDigitPal;
        hBgPalette = wSelectPal;
        GetTilemapAddr(0, InstrHGetParamPlus4());
        for (i = 0; i < 3; ++i) {
            if (ptr >= (unsigned char *)0xbe78) DebugTrap();
            ch = GetScreenScratchCell2(2, i);
            WriteSongByte(0, ptr++, ch);
            if (ch) DrawStringIndexed(ch);
            else DrawStringTile20();
        }
        return 1;
    case 0x22:
        FarCall(3, InstrScreenRefresh);
        return 1;
    case 0x28:
        FarCall(3, InstrAdjustNumber);
        return 1;
    case 0xc0:
        if (!wButtonsSame) FarCall(2, (void (*)(void))(unsigned int)StopAllPlayback);
        return 1;
    case 0x80:
        if (!wButtonsSame && !wBHeld) FarCall(2, (void (*)(void))(unsigned int)StopPlayback);
        return 1;
    }
    return 0;
}

/* For a nonzero unsigned bound, adding its negation in HL carries on
   >=. Both paths discard DE, HL and flags after the guard.
replace {
xor a,a
inc hl
ld a,(hl)
sbc a,#%2 ; 2
inc hl
ld a,(hl)
sbc a,#%3 ; 2
jp c,%4
call %5
} by {
inc hl
ld e,(hl)
inc hl
ld d,(hl)
ld hl,#-(%3*256+%2)
add hl,de
jp nc,%4
call %5
}
*/

/* The same bound check with a fresh stack address.
replace {
xor a,a
lda hl,%1
ld a,(hl)
sbc a,#%2 ; 2
inc hl
ld a,(hl)
sbc a,#%3 ; 2
jp c,%4
call %5
} by {
lda hl,%1
ld e,(hl)
inc hl
ld d,(hl)
ld hl,#-(%3*256+%2)
add hl,de
jp nc,%4
call %5
}
*/

/* A direct address load into DE leaves the previous literal in A.
replace {
ld a,#%1
ld (de),a
ld de,#%2 + %3 + %4
ld a,#%1
ld (de),a
} by {
ld a,#%1
ld (de),a
ld de,#%2 + %3 + %4
ld (de),a
}
*/

/* Forward a computed byte from A into PUSH AF after a private stack store.
replace {
lda hl,%1
ld a,(hl)
add a,%2
ld (hl),a
ld a,(hl)
push af
} by {
lda hl,%1
ld a,(hl)
add a,%2
ld (hl),a
push af
}
*/
