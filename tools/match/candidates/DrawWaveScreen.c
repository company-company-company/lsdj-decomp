extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern void FarCallPointer(unsigned char bank, void (*address)(void)) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawTopBar(void);
extern void MapDrawTopRow(void);
extern void ChainDrawWaveform(void) nonbanked;
extern void ChainDrawRow16(void) nonbanked;

void DrawWaveScreen(void) nonbanked {
    ChainDrawWaveform();
    hBgDigitPalette = 4;
    hBgPalette = 1;
    FarCall(1, (unsigned int)DrawTopBar);
    ChainDrawRow16();
    FarCallPointer(5, MapDrawTopRow);
}
