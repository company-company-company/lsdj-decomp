extern sfr unsigned char hGameboyType;
extern unsigned char wShadowDigitPal, wSelectDigitPal, wShadowPal, wSelectPal, wFont, wColorSet;
extern unsigned char *wTileSlotPtr;
extern const unsigned char FontDefault[], FontDefaultAlt[], FontDefaultInv[];
extern const unsigned char FontOne[], FontOneAlt[], FontOneInv[];
extern const unsigned char FontTwo[], FontTwoAlt[], FontTwoInv[], CommonTiles[];
extern void ResetDisplayState(void) nonbanked;
extern unsigned char *LoadTilesDispatch(const unsigned char *tiles) nonbanked;
extern void GfxFillVramRegions(void) nonbanked;
extern void GfxCopyVramRegion(unsigned char *src, unsigned char *dst) nonbanked;
extern void RequestTileSlot(unsigned char *slot) nonbanked;

void InitScreenPalettes(void) nonbanked {
    const unsigned char *font, *alt, *inverse;
    ResetDisplayState();
    if (hGameboyType) {
        wShadowDigitPal = 4;
        wSelectDigitPal = 4;
        wShadowPal = 1;
        wSelectPal = 1;
        font = FontDefault;
        switch (wFont) {
        case 1: font = FontOne; break;
        case 2: font = FontTwo; break;
        }
        wTileSlotPtr = LoadTilesDispatch(font);
    } else {
        font = FontDefault;
        alt = FontDefaultAlt;
        inverse = FontDefaultInv;
        switch (wFont) {
        case 1:
            font = FontOne;
            alt = FontOneAlt;
            inverse = FontOneInv;
            break;
        case 2:
            font = FontTwo;
            alt = FontTwoAlt;
            inverse = FontTwoInv;
            break;
        }
        wTileSlotPtr = LoadTilesDispatch(font);
        LoadTilesDispatch((const unsigned char *)(unsigned int)inverse);
        LoadTilesDispatch((const unsigned char *)(unsigned int)alt);
        if (wColorSet & 2)
            GfxFillVramRegions();
    }
    LoadTilesDispatch(CommonTiles);
    GfxCopyVramRegion((unsigned char *)0x9020, (unsigned char *)0x8030);
    GfxCopyVramRegion((unsigned char *)0x9280, (unsigned char *)0x8040);
    RequestTileSlot(wTileSlotPtr);
}
