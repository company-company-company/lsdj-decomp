/* Bank 6: scale a chain display value into the visible range. */

extern unsigned char DivU8(unsigned char dividend, unsigned char divisor) nonbanked;

unsigned char ChainScaleValue(unsigned char value) nonbanked {
    unsigned char scaled;

    scaled = DivU8(value, 15);
    scaled += 25;
    if (scaled > 26) scaled += 5;
    return scaled;
}
