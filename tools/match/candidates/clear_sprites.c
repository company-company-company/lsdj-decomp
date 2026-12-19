/* Hide the three wave-editor sprites by clearing their OAM Y coordinates. */
void ClearSprites012(void) nonbanked {
    *(unsigned char *)0xdd00 = 0;
    *(unsigned char *)0xdd04 = 0;
    *(unsigned char *)0xdd08 = 0;
}

/* Hide marker/cursor sprites, reset marker attributes, and request upload. */
extern unsigned char OamDirty;

void ClearMarkerSprites(void) nonbanked {
    *(unsigned char *)0xdd0c = 0;
    *(unsigned char *)0xdd10 = 0;
    *(unsigned char *)0xdd14 = 0;
    *(unsigned char *)0xdd18 = 0;
    *(unsigned char *)0xdd1c = 0;
    *(unsigned char *)0xdd20 = 0;
    *(unsigned char *)0xdd24 = 0;
    *(unsigned char *)0xdd28 = 0;
    *(unsigned char *)0xdd2d = 0;
    *(unsigned char *)0xdd31 = 0;
    *(unsigned char *)0xdd35 = 0;
    *(unsigned char *)0xdd39 = 0;
    *(unsigned char *)0xdd3d = 0;
    *(unsigned char *)0xdd41 = 0;
    *(unsigned char *)0xdd45 = 0;
    *(unsigned char *)0xdd49 = 0;
    *(unsigned char *)0xdd0f = 0;
    *(unsigned char *)0xdd13 = 0;
    *(unsigned char *)0xdd17 = 0;
    *(unsigned char *)0xdd1b = 0;
    *(unsigned char *)0xdd1f = 0;
    *(unsigned char *)0xdd23 = 0;
    *(unsigned char *)0xdd27 = 0;
    *(unsigned char *)0xdd2b = 0;
    OamDirty = 1;
}
