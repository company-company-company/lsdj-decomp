extern void KbdReadByte(void) nonbanked;
extern unsigned char SongDequeueByte(void) nonbanked;

unsigned char KbdPollScancode(void) nonbanked {
    unsigned char i;
    unsigned char code;

    KbdReadByte();
    for (i = 0; i != 20; ++i) {
        if (SongDequeueByte() != 3)
            return 0;
        code = SongDequeueByte();
        if (code == 7)
            goto readSuffix;
        if (code == 0x27)
            continue;
        goto invalid;

readSuffix:
        if (SongDequeueByte() != 0x27)
            return 0;
        continue;
invalid:
        return 0;
    }
    return 1;
}
