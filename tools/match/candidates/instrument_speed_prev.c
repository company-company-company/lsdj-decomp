/* Reverse the encoded speed mode, stopping at zero. */
extern unsigned char GetInstrFlags53(void) nonbanked;
extern void SetInstrFlags54(unsigned char value) nonbanked;

void InstrField5Prev(void) nonbanked {
    unsigned char value = GetInstrFlags53();
    if (value) {
        value -= 2;
        if (value == 0xff) value = 4;
        SetInstrFlags54(value);
    }
}
