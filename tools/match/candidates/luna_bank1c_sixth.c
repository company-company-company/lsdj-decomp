/* Bank 1C $594A-$595E: test whether the visible file-name row is too long. */
extern unsigned char wFileCursor;
extern unsigned char wFileScroll;

unsigned char FileCheckNameLen(void) nonbanked {
    unsigned char distance = (unsigned char)(wFileCursor - wFileScroll);
    return (unsigned char)(distance > 0x0b);
}
