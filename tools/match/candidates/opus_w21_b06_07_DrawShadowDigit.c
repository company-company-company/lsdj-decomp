extern unsigned char wShadowDigitPal, wShadowPal, wTempo, wChainTempoShadow;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned char wChanModFlag[], wChanModType[], wChanDispNote[], wChanDispNoteTimer[];
extern char TxtClearNote[];
extern void DrawKitSampleNames(unsigned char channel, unsigned char note) nonbanked;
extern void PositionWavSprites(void) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawTempoField(void) nonbanked;
extern void ChainUpdateScope(void) nonbanked;

void DrawShadowDigit(void) nonbanked {
    unsigned char i;
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    for (i = 0; i < 4; i++) {
        unsigned char note;
        unsigned char skip = (wChanModFlag[i] & 0x80) && !wChanModType[i];
        if (skip)
            continue;
        note = wChanDispNote[i];
        if (note) {
            DrawKitSampleNames(i, note);
            wChanDispNote[i] = 0;
            if (i == 2)
                PositionWavSprites();
            wChanDispNoteTimer[i] = 25;
        } else {
            if ((note = wChanDispNoteTimer[i]) != 0) {
                if (note == 1) {
                    GetTilemapAddr(17, i + 6);
                    DrawString(TxtClearNote);
                }
                wChanDispNoteTimer[i] = note - 1;
            }
        }
    }
    if (wTempo != wChainTempoShadow) {
        wChainTempoShadow = wTempo;
        DrawTempoField();
    }
    ChainUpdateScope();
}
