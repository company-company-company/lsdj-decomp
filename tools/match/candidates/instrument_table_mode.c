/* Move backward/forward between table-disabled, enabled, and automatic modes,
 * then redraw the two table fields using selection and shadow palettes. */
extern unsigned char ButtonsSame;
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern unsigned char GetInstrTable(void) nonbanked;
extern void SetInstrTable(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void GetInstrType1F(void);
extern void GetInstrTable1F2(void);
extern unsigned char SelectDigitPal;
extern unsigned char SelectPal;
extern unsigned char ShadowDigitPal;
extern unsigned char ShadowPal;
extern unsigned int VramCursor;
extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;

void SetInstrFlags52(void) nonbanked {
    if (ButtonsSame) return;
    if (ReadCurInstrByte(5) & 8) {
        WriteCurrentInstrByte(5, ReadCurInstrByte(5) & 0xf7);
    } else {
        WriteCurrentInstrByte(6, ReadCurInstrByte(6) & 0xdf);
    }
    BgDigitPalette = SelectDigitPal;
    BgPalette = SelectPal;
    FarCall(31, (unsigned int)GetInstrType1F);
    ++VramCursor;
    BgDigitPalette = ShadowDigitPal;
    BgPalette = ShadowPal;
    FarCall(31, (unsigned int)GetInstrTable1F2);
}

void SetInstrFlags53(void) nonbanked {
    if (ButtonsSame) return;
    if (GetInstrTable()) {
        WriteCurrentInstrByte(5, ReadCurInstrByte(5) | 8);
    } else {
        SetInstrTable();
    }
    BgDigitPalette = SelectDigitPal;
    BgPalette = SelectPal;
    FarCall(31, (unsigned int)GetInstrType1F);
    ++VramCursor;
    BgDigitPalette = ShadowDigitPal;
    BgPalette = ShadowPal;
    FarCall(31, (unsigned int)GetInstrTable1F2);
}
