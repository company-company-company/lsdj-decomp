/* Compress the working song and chain its output blocks. */
/* wBlockDstPage aliases the high byte of wCompDst. */
extern unsigned int wCompDst, wCompSrc;
extern unsigned char wDecompPos, wCompBank, wFileBlockIdx, wBlockDstPage;
extern unsigned char wCompressionState;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern unsigned char ReadWorkingSongByte(unsigned int offset) nonbanked;
extern unsigned char FileReadCompressedBlock(void) nonbanked;
extern void WriteCompressedByte(unsigned char value) nonbanked;
extern void FileCompressRun(unsigned char value) nonbanked;
extern unsigned char FindFreeBlock(unsigned char *bank, unsigned int *address) nonbanked;
extern void FileWriteCompressedSram(void) nonbanked;

unsigned char CompressSong(void) nonbanked {
    unsigned char current, next, frames, bank;
    unsigned int address;
    wCompDst = 0;
    wDecompPos = 0;
    wCompressionState = 0xff;
    current = ReadSongByte(0, (unsigned int)0xa000);
    next = ReadSongByte(0, (unsigned int)0xa001);
    do {
        if (current == 0xc0) {
            WriteCompressedByte(0xc0);
            WriteCompressedByte(0xc0);
            current = next;
            if (++wCompDst <= 0x7ffeu)
                next = ReadWorkingSongByte(wCompDst + 1);
        } else if (current == 0x71 && next == 0x32 && FileReadCompressedBlock()) {
            frames = 0;
            do {
                ++frames;
                wCompDst += 16;
            } while (FileReadCompressedBlock() && frames != 0xff);
            WriteCompressedByte(0xe0);
            WriteCompressedByte(0xf0);
            WriteCompressedByte(frames);
            current = ReadWorkingSongByte(wCompDst);
            next = ReadWorkingSongByte(wCompDst + 1);
        } else if (current == 0xe0) {
            WriteCompressedByte(0xe0);
            WriteCompressedByte(0xe0);
            current = next;
            if (++wCompDst <= 0x7ffeu)
                next = ReadWorkingSongByte(wCompDst + 1);
        } else if (current == next && wCompDst <= 0x7ffcu &&
                   next == ReadWorkingSongByte(wCompDst + 2) &&
                   ReadWorkingSongByte(wCompDst + 2) == ReadWorkingSongByte(wCompDst + 3)) {
            FileCompressRun(current);
            if (wCompDst <= 0x7fffu) {
                current = ReadWorkingSongByte(wCompDst);
                if (wCompDst <= 0x7ffeu)
                    next = ReadWorkingSongByte(wCompDst + 1);
            }
        } else {
            WriteCompressedByte(current);
            current = next;
            if (++wCompDst <= 0x7ffeu)
                next = ReadWorkingSongByte(wCompDst + 1);
        }
        if (wDecompPos > 251 && (wCompSrc & 0x100u)) {
            WriteCompressedByte(0xe0);
            if (!FindFreeBlock(&bank, &address))
                return 0;
            WriteCompressedByte(wFileBlockIdx);
            if (wDecompPos)
                FileWriteCompressedSram();
            wCompBank = bank;
            wCompSrc = address;
        }
    } while (!(wBlockDstPage & 0x80));
    WriteCompressedByte(0xe0);
    WriteCompressedByte(0xff);
    if (wDecompPos)
        FileWriteCompressedSram();
    return 1;
}
