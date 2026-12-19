/* The inherited SetInstrLen name denotes allocating a free synth slot,
 * drawing its number, and storing the slot in instrument byte 3's high nibble. */
extern unsigned char ShowOutOfSynths(void) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern unsigned char SelectDigitPal;
extern unsigned char SelectPal;

#define FieldX (*(unsigned char *)0x4046)
#define FieldY (*(unsigned char *)0x4089)
extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;

void SetInstrLen(void) nonbanked {
    unsigned char slot = ShowOutOfSynths();
    if (slot == 0xff) {
        return;
    }
    GetTilemapAddr(FieldX, FieldY);
    BgDigitPalette = SelectDigitPal;
    BgPalette = SelectPal;
    DrawByte(slot);
    WriteCurrentInstrByte(3, slot << 4);
}
