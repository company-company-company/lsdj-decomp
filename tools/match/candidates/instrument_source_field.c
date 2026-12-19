/* The inherited GetInstrLen name draws the WAVE/SYNTH source field. */
extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
extern unsigned char ShadowDigitPal;
extern unsigned char ShadowPal;
extern unsigned int VramCursor;
extern unsigned char InstrByte9IsZero(void) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern char WaveSourceNames[];
extern char TxtSynthSource3[];
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern void UpdateInstrEnvelope(void) nonbanked;

void GetInstrLen(void) nonbanked {
    BgDigitPalette = 4;
    BgPalette = 1;
    VramCursor = 0x9980;
    if (InstrByte9IsZero()) {
        DrawString(WaveSourceNames);
        VramCursor = 0x998b;
        DrawTextField(11, 12, 1, 1);
        BgDigitPalette = ShadowDigitPal;
        BgPalette = ShadowPal;
        DrawHexByte(ReadCurInstrByte(3));
    } else {
        DrawString(TxtSynthSource3);
        VramCursor = 0x998b;
        DrawTextField(11, 12, 1, 0);
        DrawStringIndexed(' ');
        BgDigitPalette = ShadowDigitPal;
        BgPalette = ShadowPal;
        DrawByte(ReadCurInstrByte(3) >> 4);
    }
}

void InstrEnvelopeChanged(void) nonbanked {
    FarCallPointer(27, UpdateInstrEnvelope);
}
