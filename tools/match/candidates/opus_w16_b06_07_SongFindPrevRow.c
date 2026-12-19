extern unsigned char wSongRow;
extern unsigned char IsBookmarked(unsigned char row) nonbanked;

void SongFindPrevRow(void) nonbanked {
    unsigned char step;

    for (step = 1; step < 16; step++) {
        if ((unsigned char)(wSongRow - step) == 0xff) {
            wSongRow = 0;
            return;
        }
        if (IsBookmarked(wSongRow - step)) {
            wSongRow = wSongRow - step;
            return;
        }
    }
    wSongRow -= 16;
    if (wSongRow == 0xff)
        wSongRow = 0;
}
