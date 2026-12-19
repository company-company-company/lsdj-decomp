extern unsigned char wBootHwId, wColorSet;
extern volatile sfr unsigned char rLCDC;
extern volatile sfr unsigned char rBGP, rOBP0;
extern unsigned int ColorSets[], wFileNameTmp[];
extern unsigned char MulU8(unsigned char a, unsigned char b) nonbanked;
extern void set_bkg_palette(unsigned char start, unsigned char count, unsigned int *data) nonbanked;
extern void UiLoadObjPalette(unsigned char start, unsigned char count, unsigned int *data) nonbanked;
extern void memcpy(void *dst, const void *src, unsigned int count) nonbanked;

void ApplyColorSet(void) nonbanked {
    unsigned int *palette;
    unsigned char shade;
    if (wBootHwId == 0x11) {
        rLCDC &= 0x7f;
        palette = ColorSets + MulU8(wColorSet, 20);
        set_bkg_palette(0, 5, palette);
        UiLoadObjPalette(0, 2, palette);
        memcpy(wFileNameTmp, palette + 5, 8);
        UiLoadObjPalette(2, 1, wFileNameTmp);
        rLCDC |= 0x80;
    } else {
        shade = (wColorSet & 1) ? 0x1b : 0xe4;
        rOBP0 = rBGP = shade;
    }
}
