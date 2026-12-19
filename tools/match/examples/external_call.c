extern unsigned char helper(unsigned char value) nonbanked;

unsigned char call_helper(unsigned char value) nonbanked {
    return helper(value);
}
