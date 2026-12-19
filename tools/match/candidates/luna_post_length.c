extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern unsigned char InstrByte9IsZero(void) nonbanked;
extern void SetInstrLen2(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void CloneInstrTable(void) nonbanked;
extern unsigned char wInstrField;
extern unsigned char wInstrEditLatch;

void GetInstrType4(void) nonbanked {
    if ((ReadCurInstrByte(0) & 3) == 1 && wInstrField == 9 && !InstrByte9IsZero()) {
        SetInstrLen2();
    } else {
        FarCall(1, (unsigned int)CloneInstrTable);
    }
    wInstrEditLatch = 0;
}
