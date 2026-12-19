/* Instrument table-number controls. Bit 5 enables the table; bits 0-4
 * select it. Inherited names are retained for compatibility with the map. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void GetInstrTable1F2(void);
extern void SetInstrFlags52(void) nonbanked;
extern void GetInstrType2(void) nonbanked;
extern void GetInstrType(void) nonbanked;
extern unsigned char ButtonsSame;
extern unsigned char InstrField;

void SetInstrTable4(void) nonbanked {
    unsigned char value = ReadCurInstrByte(6);
    if (value & 0x20) {
        if ((value & 0x1f) == 0x1f) return;
        WriteCurrentInstrByte(6, ++value);
        FarCall(31, (unsigned int)GetInstrTable1F2);
    }
}

void SetInstrTable5(void) nonbanked {
    unsigned char value = ReadCurInstrByte(6);
    if (value & 0x20) {
        if (!(value & 0x1f)) {
            if (ButtonsSame) return;
            SetInstrFlags52();
            SetInstrFlags52();
            GetInstrType2();
            --InstrField;
            GetInstrType();
        } else {
            WriteCurrentInstrByte(6, --value);
            FarCall(31, (unsigned int)GetInstrTable1F2);
        }
    }
}

void SetInstrTable2(void) nonbanked {
    unsigned char value = ReadCurInstrByte(6);
    if (!(value & 0x20)) return;
    if (ButtonsSame) return;
    WriteCurrentInstrByte(6, value | 0x10);
    FarCall(31, (unsigned int)GetInstrTable1F2);
}

void SetInstrTable6(void) nonbanked {
    unsigned char value = ReadCurInstrByte(6);
    if (value & 0x20) {
        WriteCurrentInstrByte(6, value & 0xef);
        FarCall(31, (unsigned int)GetInstrTable1F2);
    }
}
