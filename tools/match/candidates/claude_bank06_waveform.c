/* Bank 06 wave-screen waveform sprites (<- DrawWaveScreen). */

extern void SetOAMByte(unsigned int offset, unsigned char value) nonbanked;
extern void ChainSetCursorSprite(void) nonbanked;

/* Two columns of eight 8x8 sprites (tile 5, attribute $82) stacked from
 * Y=$40 to $78 starting at OAM byte $0C; X is placed by the cursor code. */
void ChainDrawWaveform(void) nonbanked {
    unsigned char y;
    unsigned char oam = 0x0c;

    for (y = 0x40; (unsigned int)y != 0x80; y += 8) {
        SetOAMByte(oam++, y);
        oam++;
        SetOAMByte(oam++, 5);
        SetOAMByte(oam++, 0x82);
    }
    for (y = 0x40; (unsigned int)y != 0x80; y += 8) {
        SetOAMByte(oam++, y);
        oam++;
        SetOAMByte(oam++, 5);
        SetOAMByte(oam++, 0x82);
    }
    ChainSetCursorSprite();
}
