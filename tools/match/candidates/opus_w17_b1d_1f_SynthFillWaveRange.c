void SynthFillWaveRange(unsigned char start, unsigned char end,
                        unsigned char *curve) nonbanked {
    unsigned char index;
    if (end >= start) {
        end -= start;
        if (end < 255) end++;
        for (index = 0; index < 16; index++) {
            *curve = start + (((unsigned int)index * end) >> 4);
            curve++;
        }
    } else {
        start -= end;
        if (start < 255) start++;
        for (index = 15; index != 255; index--) {
            *curve = end + (((unsigned int)index * start) >> 4);
            curve++;
        }
    }
}
