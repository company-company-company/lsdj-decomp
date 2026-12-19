extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern volatile sfr unsigned char rVBK;
extern unsigned char hGameboyType;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned char wSelectDigitPal;
extern unsigned char wSelectPal;
extern unsigned char wChanModFlag[4];
extern unsigned char wChanModType[4];
extern unsigned char wMuteVisible[4];
extern unsigned char *wDedupPtr;
extern unsigned char SelectedAttributes[4];
extern unsigned char NormalAttributes[4];
extern char ChannelLabels[];
extern char MuteLabel[];
extern char LeftLabel[];
extern char RightLabel[];
extern char BlankLabel[];
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern unsigned int StringLength(char *text) nonbanked;
extern void CopyToBgTilemap(unsigned char x, unsigned char y, unsigned char width,
                            unsigned char height, unsigned char *tiles) nonbanked;

void DrawChanStatus(unsigned char channel) nonbanked {
    unsigned char row = channel + 6;
    char *label;

    GetTilemapAddr(16, row);
    if (wChanModFlag[channel] & 0x80) {
        label = MuteLabel;
        hBgDigitPalette = wSelectDigitPal;
        hBgPalette = wSelectPal;
        switch (wChanModType[channel]) {
        case 0: wMuteVisible[channel] = 1; break;
        case 1: label = LeftLabel; break;
        case 2: label = RightLabel; break;
        }
        DrawString(label);
        if (hGameboyType) {
            rVBK = 1;
            CopyToBgTilemap(16, row, StringLength(label), 1, SelectedAttributes);
            rVBK = 0;
        }
    } else {
        hBgDigitPalette = 4;
        hBgPalette = 1;
        DrawStringIndexed(ChannelLabels[channel]);
        wDedupPtr = &wMuteVisible[channel];
        if (*wDedupPtr) {
            *wDedupPtr = 0;
            hBgDigitPalette = wShadowDigitPal;
            hBgPalette = wShadowPal;
            DrawString(BlankLabel);
        }
        if (hGameboyType) {
            rVBK = 1;
            CopyToBgTilemap(16, row, 4, 1, NormalAttributes);
            rVBK = 0;
        }
    }
}
