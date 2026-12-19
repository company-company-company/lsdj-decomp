extern const unsigned char SpeedGlyphTiles[];
extern void DrawStringIndexed(unsigned char character) nonbanked;

void DrawSpeedGlyph(unsigned char speed) nonbanked {
    signed char tile;
    unsigned char index;
    index = speed;
    index &= 0x07;
    tile = SpeedGlyphTiles[index];
    DrawStringIndexed(tile);
    DrawStringIndexed(tile);
}
