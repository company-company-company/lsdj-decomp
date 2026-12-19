/* Advance the encoded speed mode: 0, 2, 4, 1, 3, 5. */
extern unsigned char GetInstrFlags53(void) nonbanked;
extern void SetInstrFlags54(unsigned char value) nonbanked;

void InstrField5Next(void) nonbanked {
    unsigned char value = GetInstrFlags53();
    if (value < 5) {
        value += 2;
        if (value == 6) value = 1;
        SetInstrFlags54(value);
    }
}
