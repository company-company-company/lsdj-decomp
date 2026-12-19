/* Bank 1C $5563-$5596: bounds-checked file-screen field draw. */
extern unsigned char wFileCursor;
extern unsigned char wFileScroll;
extern void DebugTrap(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char width,
                          unsigned char y, unsigned char value) nonbanked;

void FileDrawFieldChecked(unsigned char value) nonbanked {
    unsigned char row = (unsigned char)(wFileCursor - wFileScroll);
    if (row >= 0x10)
        DebugTrap();
    row = (unsigned char)(wFileCursor + 4);
    row -= wFileScroll;
    DrawTextField(0x03, row, 0x0e, value);
}
