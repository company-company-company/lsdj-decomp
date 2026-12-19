extern unsigned char wSyncTick;

unsigned char ChainSyncStatusFlag(void) nonbanked {
    unsigned char sync = !(wSyncTick & 0xf0);
    unsigned char lead = !(wSyncTick == 0xff);
    return sync && lead;
}
