extern void SetOAMByte(unsigned int offset, unsigned char value) nonbanked;

void PositionWavSprites(void) nonbanked {
    SetOAMByte(0, 0x68);
    SetOAMByte(4, 0x68);
    SetOAMByte(8, 0x68);
}

void SetSpriteX(unsigned char sprite, unsigned char column) nonbanked {
    SetOAMByte(sprite * 4 + 13, column * 8 + 8);
}

void SetSpriteY(unsigned char sprite, unsigned char row) nonbanked {
    unsigned char y;

    if (row > 15) {
        row = (unsigned char)-4;
    }
    y = row * 8 + 32;
    SetOAMByte(sprite * 4 + 12, y);
}

void ClearSpriteY(unsigned char sprite) nonbanked {
    SetOAMByte(sprite * 4 + 12, 0);
}

void SetSpriteTile3(unsigned char sprite) nonbanked {
    SetOAMByte(sprite * 4 + 14, 3);
}

void SetSpriteTile4(unsigned char sprite) nonbanked {
    SetOAMByte(sprite * 4 + 14, 4);
}

void SetSpriteAttr(unsigned char sprite, unsigned char value) nonbanked {
    SetOAMByte(sprite * 4 + 15, value);
}
