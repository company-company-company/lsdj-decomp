static const unsigned char values[] = {0x11, 0x22};

unsigned char read_data(unsigned char index) nonbanked {
    return values[index];
}
