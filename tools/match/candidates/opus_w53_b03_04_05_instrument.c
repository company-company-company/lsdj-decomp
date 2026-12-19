/* Display the name and type fields before delegating to the type renderer.
 * Both coordinate tables have an 18-byte row for each instrument type. */
extern unsigned char wInstrument;
extern unsigned char wInstrField;
extern unsigned char wInstrFieldCount;
extern unsigned char wNameEditBuf[];
extern unsigned char InstrFieldCounts[];
extern unsigned char InstrFieldX[];
extern unsigned char InstrFieldY[];
extern unsigned char InstrTypeNames[];
extern unsigned char hGameboyType;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern void DrawSpeechInstrScreen(void);
extern void DrawPulseInstr(void);
extern void DrawWaveInstr(void);
extern void DrawNoiseInstr(void);
extern void DrawKitInstr(void);
extern void DrawAllChanStatus(void);
extern unsigned char ClaimInstrSlot[];
extern void CopyInstrName(void);
extern void DebugTrap(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned char *address, unsigned char arg) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void WriteCurrentInstrByte(unsigned char field, unsigned char value) nonbanked;
extern void InstrScreenFrame(void) nonbanked;
extern unsigned char MulU8(unsigned char a, unsigned char b) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringIndexed(unsigned char ch) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;
extern void GetInstrType2(void) nonbanked;
extern void GetInstrType(void) nonbanked;
extern void InstrEnvelopeChanged(void) nonbanked;

void DrawInstrumentScreen(void) nonbanked {
    unsigned char i, type, base;
    unsigned int draw;
    if (wInstrument > 64)
        DebugTrap();
    if (wInstrument == 64) {
        FarCall(31, (unsigned int)DrawSpeechInstrScreen);
        return;
    }
    FarCallArg(31, ClaimInstrSlot, wInstrument);
    type = ReadCurInstrByte(0);
    if (type >= 4) {
        WriteCurrentInstrByte(0, 0);
        type = 0;
    }
    wInstrFieldCount = InstrFieldCounts[type];
    if (wInstrField >= wInstrFieldCount)
        wInstrField = wInstrFieldCount - 1;
    InstrScreenFrame();
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    base = MulU8(type, 18);
    GetTilemapAddr(InstrFieldX[(unsigned int)base], InstrFieldY[base]);
    FarCallArg(1, (unsigned char *)(unsigned int)CopyInstrName, wInstrument);
    for (i = 0; i < 5; ++i)
        DrawStringIndexed(wNameEditBuf[i] ? wNameEditBuf[i] : ' ');
    GetTilemapAddr(((unsigned char *)&InstrFieldX[base])[1],
                   ((unsigned char *)&InstrFieldY[base])[1]);
    DrawString(InstrTypeNames + MulU8(type, 6));
    switch (type) {
    case 0: draw = (unsigned int)DrawPulseInstr; break;
    case 1: draw = (unsigned int)DrawWaveInstr; break;
    case 3: draw = (unsigned int)DrawNoiseInstr; break;
    case 2: draw = (unsigned int)DrawKitInstr; break;
    }
    FarCall(31, draw);
    FarCall(31, (unsigned int)DrawAllChanStatus);
    if (hGameboyType) {
        i = wInstrField;
        for (wInstrField = 0; wInstrField < wInstrFieldCount; ++wInstrField)
            GetInstrType2();
        wInstrField = i;
    }
    GetInstrType();
    InstrEnvelopeChanged();
}
