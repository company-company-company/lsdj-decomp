extern unsigned char wSyncMode;

unsigned char ProjSyncModeIs015(void) nonbanked {
    if (wSyncMode == 0 || wSyncMode == 1 || wSyncMode == 5)
        return 1;
    return 0;
}
