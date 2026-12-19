/* Bank 1C $5531-$5562: draw the current file-screen field. */
extern unsigned char wFileField;
extern const unsigned char FileFieldTextX[];
extern const unsigned char FileFieldTextY[];
extern void DrawTextField(unsigned char x, unsigned char width,
                          unsigned char y, unsigned char value) nonbanked;

void FileDrawField(unsigned char value) nonbanked {
    unsigned char y = FileFieldTextY[wFileField];
    unsigned char x = FileFieldTextX[wFileField];
    DrawTextField(x, 2, y, value);
}
