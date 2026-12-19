/* Bank $1D: DrawGrooveScreen. */
extern void SetSpriteX(unsigned char sprite, unsigned char x) nonbanked;
extern void SetSpriteTile3(unsigned char sprite) nonbanked;
extern void DrawTopBar(void) nonbanked;
extern void DrawAllChanStatus(void) nonbanked;
extern void DrawTempoField(void) nonbanked;
extern void DrawGrooveSteps(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int function) nonbanked;

void DrawGrooveScreen(void) nonbanked {
    SetSpriteX(0, 1);
    SetSpriteTile3(0);
    FarCall(1, (unsigned int)DrawTopBar);
    DrawTempoField();
    DrawGrooveSteps();
    FarCall(0x1f, (unsigned int)DrawAllChanStatus);
}
