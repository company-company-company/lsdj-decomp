extern unsigned char wSyncMode;
extern unsigned char wSyncMode2;
extern void SyncApplyMode(void) nonbanked;

void LoadSyncSetting(void) nonbanked {
    wSyncMode = *(unsigned char *)0xbfbd;
    wSyncMode2 = *(unsigned char *)0xbfbf;
    if (wSyncMode > 7)
        wSyncMode = 0;
    if (!wSyncMode2)
        wSyncMode2 = 6;
    SyncApplyMode();
}
