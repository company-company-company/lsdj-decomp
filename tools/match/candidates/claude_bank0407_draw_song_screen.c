/* Bank 07: screen idx 4, the song sequence (PU1/PU2/WAV/NOI columns). */

extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern void DrawTopBar(void);
extern void DrawAllChanStatus(void);
extern void MapDrawTopRow(void);
extern void SetSpriteX(unsigned char sprite, unsigned char column) nonbanked;
extern void SetSpriteTile3(unsigned char sprite) nonbanked;
extern void SongScrollToCursor(void) nonbanked;
extern void SongRedrawRow(void) nonbanked;
extern void DrawTempoField(void) nonbanked;

void DrawSongScreen(void) nonbanked {
    FarCall(1, (unsigned int)DrawTopBar);
    SetSpriteX(0, 2);
    SetSpriteX(1, 5);
    SetSpriteX(2, 8);
    SetSpriteX(3, 11);
    SetSpriteTile3(0);
    SetSpriteTile3(1);
    SetSpriteTile3(2);
    SetSpriteTile3(3);
    SetSpriteX(4, 2);
    SetSpriteX(5, 5);
    SetSpriteX(6, 8);
    SetSpriteX(7, 11);
    SetSpriteTile3(4);
    SetSpriteTile3(5);
    SetSpriteTile3(6);
    SetSpriteTile3(7);
    SongScrollToCursor();
    SongRedrawRow();
    FarCall(0x1f, (unsigned int)DrawAllChanStatus);
    DrawTempoField();
    FarCallPointer(5, MapDrawTopRow);
}
