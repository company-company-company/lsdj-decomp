extern unsigned char Random16(void) nonbanked;

unsigned char SndBank0Call6479(unsigned char limit) nonbanked {
    if (!limit)
        return 0;
    return Random16() % (unsigned char)(limit + 1);
}
