/* PhraseModeTile: select the phrase-mode tile from the current song column. */

extern unsigned char wSongCol;

unsigned char PhraseModeTile(void) nonbanked {
    unsigned char value;
    if (wSongCol == 3) value = 0x78;
    else value = 0x6c;
    return value;
}
