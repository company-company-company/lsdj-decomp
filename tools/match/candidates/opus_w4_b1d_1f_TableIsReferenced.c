extern unsigned char InstrHScanAllChainPhr(void) nonbanked;
extern unsigned char InstrHAnyCmdRef(void) nonbanked;
extern void InstrHScanTableRows(void) nonbanked;

unsigned char TableIsReferenced(void) nonbanked {
    unsigned char before = InstrHScanAllChainPhr();
    if (InstrHAnyCmdRef()) return 0;
    InstrHScanTableRows();
    return before - InstrHScanAllChainPhr();
}
