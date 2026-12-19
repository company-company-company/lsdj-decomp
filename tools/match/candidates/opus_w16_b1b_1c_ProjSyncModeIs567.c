extern unsigned char wSyncMode;

unsigned char ProjSyncModeIs567(void) nonbanked {
    if (wSyncMode == 5 || wSyncMode == 6 || wSyncMode == 7)
        return 1;
    return 0;
}
