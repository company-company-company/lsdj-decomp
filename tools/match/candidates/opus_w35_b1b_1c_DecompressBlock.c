extern unsigned char ReadCompressedByte(void) nonbanked;
extern void FilePutDecompByte(unsigned char value) nonbanked;
extern void EmitDefaultWave(void) nonbanked;
extern void EmitDefaultInstrument(void) nonbanked;
extern void WriteDecompByte(unsigned char value) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern void DrawStringIndexed(unsigned char index) nonbanked;
extern void FlushBlockToSram(void) nonbanked;
extern void (*wBlockSinkPtr)(void);
extern unsigned int wVramCursor;
extern unsigned char wCompProgress, wFileFirstChar;

unsigned char DecompressBlock(void) nonbanked {
    unsigned char token;
    switch (token = ReadCompressedByte()) {
    case 0xe0:
        FilePutDecompByte(0xe0);
        break;
    case 0xf0:
        token = ReadCompressedByte();
        while (token--)
            EmitDefaultWave();
        break;
    case 0xf1:
        token = ReadCompressedByte();
        while (token--)
            EmitDefaultInstrument();
        break;
    case 0xff:
        return 1;
    default:
        if (wBlockSinkPtr == FlushBlockToSram) {
            wVramCursor = (unsigned int)0x98ec;
            DrawByte(++wCompProgress);
            DrawStringIndexed('/');
            DrawByte(wFileFirstChar);
        }
        WriteDecompByte(token);
    }
    return 0;
}
