/* Shared instrument-screen frame, including map row and status bar. */
extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
/* The two address spellings preserve the period compiler's pointer/word
 * materialization; both have the same two-byte bank-call ABI. */
extern void FarCallPointer(unsigned char bank, void (*address)(void)) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void MapDrawTopRow(void);
extern void DrawTopBar(void);
extern void DrawTempoField(void) nonbanked;
extern void ClearMarkerSprites(void) nonbanked;

void InstrScreenFrame(void) nonbanked {
    BgDigitPalette = 4;
    BgPalette = 1;
    FarCallPointer(5, MapDrawTopRow);
    FarCall(1, (unsigned int)DrawTopBar);
    DrawTempoField();
    ClearMarkerSprites();
}
