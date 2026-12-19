void FileCheckByte6973(unsigned char *address) nonbanked {
    unsigned char value, high;
    unsigned char *p = address;
    value = *p;
    high = value & 0xf0;
    if (high != 0x80) {
        *p = high;
        value++;
        value &= 0x0f;
        high |= value;
        *p = high;
    }
}
