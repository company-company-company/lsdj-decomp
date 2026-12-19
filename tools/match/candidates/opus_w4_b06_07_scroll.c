extern unsigned char wSongRow, wSongScroll;

void SongScrollToCursor(void) nonbanked {
    if (wSongRow < wSongScroll)
        wSongScroll = wSongRow;
    else if ((unsigned char)(wSongRow - wSongScroll) & 0xf0)
        wSongScroll = wSongRow - 15;
}
