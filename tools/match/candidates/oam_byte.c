/* Update one shadow-OAM byte and mark it dirty only when it changes. */
extern unsigned char wOamDirty;

void SetOAMByte(unsigned int offset, unsigned char value) nonbanked {
    unsigned char *cell = (unsigned char *)0xdd00 + offset;
    if (value == *cell) return;
    *cell = value;
    wOamDirty = 1;
}
