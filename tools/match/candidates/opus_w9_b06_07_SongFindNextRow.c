extern unsigned char wSongRow;
extern unsigned char IsBookmarked(unsigned char row) nonbanked;

void SongFindNextRow(void) nonbanked {
    unsigned char step;

    for (step = 1; step < 16; step++) {
        if ((unsigned char)(step + wSongRow) == 0) {
            wSongRow = 0xff;
            return;
        }
        if (IsBookmarked(step + wSongRow)) {
            wSongRow = step + wSongRow;
            return;
        }
    }
    wSongRow += 16;
    if (wSongRow > 0xbf)
        wSongRow = 0xbf;
}
