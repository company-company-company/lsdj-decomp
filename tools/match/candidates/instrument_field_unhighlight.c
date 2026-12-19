/* Restore the selected field to palette 1. Legacy name retained for maps. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern unsigned char InstrByte9IsZero(void) nonbanked;
extern unsigned char MulU8(unsigned char left, unsigned char right) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;
extern unsigned char InstrField;
extern unsigned char InstrFieldX[];
extern unsigned char InstrFieldY[];
extern unsigned char InstrFieldW[];

void GetInstrType2(void) nonbanked {
    unsigned char type;
    unsigned char start;
    unsigned char end;
    unsigned char row;
    type = ReadCurInstrByte(0) & 3;
    if (type == 1) {
        if (InstrByte9IsZero()) {
            if (InstrField == 9) {
                DrawTextField(11, 12, 2, 1);
                return;
            }
        }
    }
    type = MulU8(type, 18);
    start = ((unsigned char *)(InstrFieldX + type))[InstrField];
    end = start + ((unsigned char *)(InstrFieldW + type))[InstrField];
    row = ((unsigned char *)(InstrFieldY + type))[InstrField];
    DrawTextField(start, row, end - start, 1);
}
