extern unsigned char wSongCol, wPlayChanFirst, wPlayChanLast;
extern unsigned char wCurrentScreen, wCursorMode, wSelLeft;

void SndCheckChanMode(void) nonbanked {
    wPlayChanFirst = wSongCol;
    wPlayChanLast = wSongCol;
    if (wCurrentScreen == 4 && wCursorMode == 4) {
        if (wSelLeft < wSongCol)
            wPlayChanFirst = wSelLeft;
        else
            wPlayChanLast = wSelLeft;
    }
}
