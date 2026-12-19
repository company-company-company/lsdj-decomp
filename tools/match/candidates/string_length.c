int StringLength(const char *text) nonbanked {
    int length;

    length = 0;
    while (*text++) {
        length++;
    }
    return length;
}
