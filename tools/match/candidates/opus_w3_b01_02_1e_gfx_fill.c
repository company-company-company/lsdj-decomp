extern void WriteVramByteSafe(unsigned char *address, unsigned char value) nonbanked;

void GfxFillVramRegions(void) nonbanked {
    unsigned char *p;
    for (p = (unsigned char *)0x9480; p != (unsigned char *)0x9800; p += 2)
        WriteVramByteSafe(p, 0xff);
    for (p = (unsigned char *)0x8800; p != (unsigned char *)0x88d0; p += 2)
        WriteVramByteSafe(p, 0xff);
}
