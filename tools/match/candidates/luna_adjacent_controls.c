/* Bank 3 SetInstrType, $5128-$5180.  The redraw target is passed to
 * FarCall as a word address because the ROM prepares BC, then pushes HL. */
extern unsigned char ButtonsSame;
extern unsigned char InstrField;
extern volatile unsigned char InstrFieldCounts[];
extern void WriteCurrentInstrByte(unsigned char offset,
                                  unsigned char value) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void KitSelectEnsure(void) nonbanked;
extern void DrawInstrumentScreen(void) nonbanked;
extern void UiDrawTextHw(void) nonbanked;

void SetInstrType(unsigned char type) nonbanked {
    unsigned char selectedType;
    unsigned char count;

    if (ButtonsSame) return;
    selectedType = type;

    count = InstrFieldCounts[selectedType];
    if (InstrField >= count) InstrField = count - 1;
    WriteCurrentInstrByte(0, selectedType);
    FarCall(1, (unsigned int)UiDrawTextHw);
    if (selectedType == 2) KitSelectEnsure();
    DrawInstrumentScreen();
}
