/* The inherited symbol GetInstrType is misleading: this routine draws the
 * selected instrument field's highlight, and does not return the type. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern unsigned char InstrByte9IsZero(void) nonbanked;
extern unsigned char MulU8(unsigned char left, unsigned char right) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;
extern unsigned char InstrField;
extern unsigned char GameboyType;
extern unsigned char InstrFieldX[];
extern unsigned char InstrFieldY[];
extern unsigned char InstrFieldW[];

void GetInstrType(void) nonbanked {
    unsigned char type;
    unsigned char palette;

    type = ReadCurInstrByte(0) & 3;
    if (type == 1) {
        if (InstrByte9IsZero()) {
            if (InstrField == 9) {
                DrawTextField(11, 12, 2, GameboyType ? 3 : 2);
                return;
            }
        }
    }
    if (GameboyType) {
        palette = 3;
    } else {
        palette = 2;
    }
    type = MulU8(type, 18);
    DrawTextField(((unsigned char *)(InstrFieldX + type))[InstrField],
                  ((unsigned char *)(InstrFieldY + type))[InstrField],
                  ((unsigned char *)(InstrFieldW + type))[InstrField],
                  palette);
}
