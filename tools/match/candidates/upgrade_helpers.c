unsigned char FileUpgradeClampNibble(unsigned char value) nonbanked {
    unsigned char nibble;
    unsigned char result;

    nibble = value & 0x0f;
    if (nibble > 1) {
        result = value - 1;
    } else {
        result = value;
    }
    return result;
}
