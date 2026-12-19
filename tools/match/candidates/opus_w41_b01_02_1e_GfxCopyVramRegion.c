extern signed char wVramCopyScratch;
extern unsigned char GfxReadVramByte(unsigned char *address) nonbanked;
extern void WriteVramByteSafe(unsigned char *address, unsigned char value) nonbanked;

void GfxCopyVramRegion(unsigned char *src, unsigned char *dst) nonbanked {
    unsigned char i;
    for (i = 0; i != 16; ++i) {
        wVramCopyScratch = GfxReadVramByte(src++);
        WriteVramByteSafe(dst++, (unsigned char)wVramCopyScratch);
    }
}
