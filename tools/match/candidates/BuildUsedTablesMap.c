extern unsigned char wUsedTableMap[0x20];
extern void MemSet(unsigned char *dest, unsigned char value,
                   unsigned int count) nonbanked;
extern void InstrHScanInstrTables(void) nonbanked;
extern void InstrHScanUsedPhrases(void) nonbanked;
extern unsigned char InstrHProcessUsedTables(void) nonbanked;
extern unsigned char InstrHCollectUsedTables(void) nonbanked;

unsigned char BuildUsedTablesMap(void) nonbanked {
    MemSet(wUsedTableMap, 0, 0x20);
    InstrHScanInstrTables();
    InstrHScanUsedPhrases();
    while (InstrHProcessUsedTables()) {}
    return InstrHCollectUsedTables();
}
