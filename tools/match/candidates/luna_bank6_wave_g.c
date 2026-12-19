extern unsigned char wSongRow;
extern unsigned char wSongCol;
extern unsigned char ReadSeqByte(unsigned char channel,
                                 unsigned char step) nonbanked;

unsigned char GetCursorChain(void) nonbanked {
    return ReadSeqByte(wSongCol, wSongRow);
}
