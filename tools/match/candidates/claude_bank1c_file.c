/* Bank 1C file-screen helpers. */
typedef void (*BlockSink)(void) nonbanked;

extern unsigned int wVramCursor;
extern BlockSink wBlockSinkPtr;
extern const char TxtVerify[];
extern void DrawString(const char *text) nonbanked;
extern void VerifyBlockAgainstSram(void) nonbanked;
extern unsigned char FileLoadSlotInfo(unsigned char slot, unsigned char verify) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

/* $4778: "VERIFY..." then re-run the slot load with the verify sink. */
unsigned char DrawVerifyPanel(unsigned char slot) nonbanked {
    wVramCursor = 0x98e3;
    DrawString(TxtVerify);
    wBlockSinkPtr = VerifyBlockAgainstSram;
    return FileLoadSlotInfo(slot, 1);
}

/* $4DD1: copy legacy tempo properties $BFB2/$BFB3 to $BFCA/$BFCB. */
void MigrateTempoProps(void) nonbanked {
    unsigned char value;
    value = ReadSongByte(1, (unsigned char *)0xbfb3);
    WriteSongByte(1, (unsigned char *)0xbfcb, value);
    value = ReadSongByte(1, (unsigned char *)0xbfb2);
    WriteSongByte(1, (unsigned char *)0xbfca, value);
}
