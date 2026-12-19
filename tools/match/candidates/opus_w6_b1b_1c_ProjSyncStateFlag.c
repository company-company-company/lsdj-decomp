extern unsigned char wSyncMode, wSyncRun, wPlayMode;

unsigned char ProjSyncStateFlag(void) nonbanked {
    return wPlayMode && ((wSyncMode == 1 && !wSyncRun) ||
                         wSyncMode == 3 || wSyncMode == 6);
}
