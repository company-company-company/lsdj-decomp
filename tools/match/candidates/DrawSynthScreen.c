extern unsigned char wSynthScreen;
extern unsigned char wSynth;
extern void DrawTopBar(void) nonbanked;
extern void DrawAllChanStatus(void) nonbanked;
extern void DrawTempoField(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int function) nonbanked;
extern void DrawSynthNumber(void) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern void MapDrawTopRow(void);

void DrawSynthScreen(void) nonbanked {
    wSynth &= 0x0f;
    wSynth += wSynthScreen << 4;
    FarCall(1, (unsigned int)DrawTopBar);
    DrawTempoField();
    FarCall(0x1f, (unsigned int)DrawAllChanStatus);
    DrawSynthNumber();
    FarCallPointer(5, MapDrawTopRow);
}
