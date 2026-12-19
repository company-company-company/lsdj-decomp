typedef unsigned char byte;

extern byte hGameboyType;
extern byte wSelHoldFrames2[];
extern volatile sfr unsigned char rVBK;
extern void DebugTrap(void) nonbanked;
extern void MemSet(byte *dest, byte value, unsigned int count) nonbanked;
extern void CopyToBgTilemap(byte x, byte y, byte width, byte height, byte *tiles) nonbanked;
extern void DrawTileRun(byte x, byte y, byte width, byte height, byte tile) nonbanked;

void DrawTextField(byte x, byte y, byte width, byte tile) nonbanked {
    if (!width)
        return;
    if (hGameboyType) {
        if (width > 20)
            DebugTrap();
        MemSet(wSelHoldFrames2, tile, width);
        rVBK = 1;
        CopyToBgTilemap(x, y, width, 1, wSelHoldFrames2);
        rVBK = 0;
    } else {
        DrawTileRun(x, y, width, 1, tile);
    }
}
