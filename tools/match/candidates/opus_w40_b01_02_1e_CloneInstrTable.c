extern unsigned char wInstrument, wInstrField, InstrTableFieldIdx[];
extern const char TxtClonedTable[];
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern unsigned char FindFreeTable(void) nonbanked;
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
extern void ShowMessage(const char *text) nonbanked;
extern void CopyTableData(unsigned char from, unsigned char to) nonbanked;
extern void WriteInstrByte(unsigned char instrument, unsigned char offset, unsigned char value) nonbanked;

void CloneInstrTable(void) nonbanked {
    unsigned char table, dest;
    if (wInstrField != InstrTableFieldIdx[ReadCurInstrByte(0) & 3])
        return;
    table = ReadCurInstrByte(6);
    if (!(table & 0x20))
        return;

    table &= 0x1f;
    dest = FarCallByte(0x1f, (unsigned int)FindFreeTable);
    if (dest == 0xff)
        return;
    ShowMessage(TxtClonedTable);
    CopyTableData(table, dest);
    WriteInstrByte(wInstrument, 6, dest | 0x20);
}
