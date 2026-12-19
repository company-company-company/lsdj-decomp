/* Bank 1C $4FA5: decompress file slot into the working song (or verify it against SRAM). */
typedef void (*BlockSink)(void) nonbanked;

extern unsigned char wDecompOk, wCompByte, wCompProgress, wDecompPos, wBlockDstBank;
extern unsigned int wCompDst;
extern BlockSink wBlockSinkPtr;
extern void DebugTrap(void) nonbanked;
extern unsigned char FileScanSlotNames(void) nonbanked;
extern void FileDecompressByte(void) nonbanked;
extern void FlushBlockToSram(void) nonbanked;
extern void VerifyBlockAgainstSram(void) nonbanked;

unsigned char FileLoadSlotInfo(unsigned char slot, unsigned char verify) nonbanked {
    unsigned char ok;
    wDecompOk = 1;
    if (slot >= 0x20)
        DebugTrap();
    wCompByte = slot;
    wCompProgress = 1;
    if (FileScanSlotNames() == 0)
        return 0;
    wDecompPos = 0;
    wCompDst = 0xa000;
    wBlockDstBank = 0;
    wBlockSinkPtr = verify ? VerifyBlockAgainstSram : FlushBlockToSram;
    FileDecompressByte();
    ok = wDecompOk && wBlockDstBank == 4;
    return ok && wCompDst == 0xa000 && !wDecompPos;
}
