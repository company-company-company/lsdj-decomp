/* Load and render the selected ordinary instrument, or the speech screen. */
extern unsigned char Instrument;
extern unsigned char InstrField;
extern unsigned char InstrFieldCount;
extern unsigned char GameboyType;
extern unsigned char ShadowDigitPal;
extern unsigned char ShadowPal;
extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
extern unsigned char InstrFieldCounts[];
extern volatile unsigned char InstrFieldX[];
extern volatile unsigned char InstrFieldY[];
extern unsigned char NameEditBuf[];
extern char InstrTypeNames[];
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern unsigned char MulU8(unsigned char left, unsigned char right) nonbanked;
extern void FarCall(unsigned char bank, unsigned int function) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int function, unsigned char value) nonbanked;
extern void FarCallArgPointer(unsigned char bank, void (*function)(unsigned char), unsigned char value) nonbanked;
extern void DrawSpeechInstrScreen(void) nonbanked;
extern void ClaimInstrSlot(unsigned char instrument) nonbanked;
extern void CopyInstrName(unsigned char instrument) nonbanked;
extern void DrawPulseInstr(void) nonbanked;
extern void DrawWaveInstr(void) nonbanked;
extern void DrawNoiseInstr(void) nonbanked;
extern void DrawKitInstr(void) nonbanked;
extern void DrawAllChanStatus(void) nonbanked;
extern void InstrScreenFrame(void) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void GetInstrType2(void) nonbanked;
extern void GetInstrType(void) nonbanked;
extern void InstrEnvelopeChanged(void) nonbanked;

void DrawInstrumentScreen(void) nonbanked {
    unsigned char i, type;
    unsigned char index;
    unsigned char row;
    unsigned int draw;
    if (Instrument > 64) DebugTrap();
    if (Instrument == 64) {
        FarCall(31, (unsigned int)DrawSpeechInstrScreen);
        return;
    }
    FarCallArg(31, 0x492a, Instrument);
    type = ReadCurInstrByte(0);
    if (type >= 4) {
        WriteCurrentInstrByte(0, 0);
        type = 0;
    }
    InstrFieldCount = InstrFieldCounts[type];
    if (InstrField >= InstrFieldCount) InstrField = InstrFieldCount - 1;
    InstrScreenFrame();
    BgDigitPalette = ShadowDigitPal;
    BgPalette = ShadowPal;
    index = MulU8(type, 18);
    row = InstrFieldY[index];
    GetTilemapAddr(InstrFieldX[index], row);
    FarCallArg(1, (unsigned int)CopyInstrName, Instrument);
    for (i = 0; i < 5; ++i) {
        unsigned char character = NameEditBuf[i];
        if (!character) character = ' ';
        DrawStringIndexed(character);
    }
    row = ((volatile unsigned char *)(InstrFieldY + index))[1];
    GetTilemapAddr(((volatile unsigned char *)(InstrFieldX + index))[1], row);
    DrawString(InstrTypeNames + MulU8(type, 6));
    switch (type) {
    case 0: draw = (unsigned int)DrawPulseInstr; break;
    case 1: draw = (unsigned int)DrawWaveInstr; break;
    case 3: draw = (unsigned int)DrawNoiseInstr; break;
    case 2: draw = (unsigned int)DrawKitInstr; break;
    }
    FarCall(31, draw);
    FarCall(31, (unsigned int)DrawAllChanStatus);
    if (GameboyType) {
        i = InstrField;
        for (InstrField = 0; InstrField < InstrFieldCount; ++InstrField) {
            GetInstrType2();
        }
        InstrField = i;
    }
    GetInstrType();
    InstrEnvelopeChanged();
}
