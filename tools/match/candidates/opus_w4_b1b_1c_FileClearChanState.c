extern unsigned char wChanActive[8];

void FileClearChanState(void) nonbanked {
    unsigned char count = 8;
    do {
        wChanActive[(unsigned char)(count - 1)] = 0;
    } while (--count);
}
