extern unsigned char wWordEditRow, wWordEditCol, wSpeechCursorRow;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;

unsigned char AccessWord(void) nonbanked {
    unsigned char *cell = (unsigned char *)0xb890 + ((unsigned int)wSpeechCursorRow << 5);
    cell += (unsigned int)wWordEditCol;
    cell += (unsigned int)(unsigned char)(wWordEditRow * 2);
    return ReadSongByte(0, cell);
}
