extern unsigned char InstrHScanPhraseCmds(void) nonbanked;
extern unsigned char InstrHScanTableCmds(void) nonbanked;

unsigned char InstrHAnyCmdRef(void) nonbanked {
    unsigned char phrase = InstrHScanPhraseCmds();
    unsigned char table = InstrHScanTableCmds();
    return phrase || table;
}
