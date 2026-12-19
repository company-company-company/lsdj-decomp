/* Bank 1C $42D6-$42E8: select the active save-half base. */
extern unsigned char wFsCheckResult;
unsigned char FileSlotHalfBase(void) nonbanked {
    return wFsCheckResult ? 0x40 : 0xc0;
}
