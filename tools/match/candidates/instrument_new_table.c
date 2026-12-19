/* Allocate a table through bank 31, enable it in instrument byte 6, set
 * selection palettes, and invoke the bank-31 table callback. */
extern unsigned char FarCallByte(unsigned char bank, unsigned int function) nonbanked;
extern void FarCall(unsigned char bank, unsigned int function) nonbanked;
extern unsigned char FindFreeTable(void) nonbanked;
extern void GetInstrTable1F2(void) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern unsigned char SelectDigitPal;
extern unsigned char SelectPal;
extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;

void SetInstrTable3(void) nonbanked {
    unsigned char table = FarCallByte(31, (unsigned int)FindFreeTable);
    if (table == 0xff) {
        return;
    }
    table |= 0x20;
    /* The period compiler drops the masked operand in this expression,
     * exactly as in the reference ROM: the written byte is just table.
     * Matching C here does not imply modern-compiler OR semantics. */
    WriteCurrentInstrByte(6, (ReadCurInstrByte(6) & 0xd0) | table);
    BgDigitPalette = SelectDigitPal;
    BgPalette = SelectPal;
    FarCall(31, (unsigned int)GetInstrTable1F2);
}
