extern unsigned char wWordEditRow, wWordEditCol, wSpeechCursorRow;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

void WriteWordCell(unsigned char value) nonbanked {
    unsigned char *cell = (unsigned char *)0xb890 + ((unsigned int)wSpeechCursorRow << 5);
    cell += (unsigned int)wWordEditCol;
    cell += (unsigned int)(unsigned char)(wWordEditRow * 2);
    WriteSongByte(0, cell, value);
}
