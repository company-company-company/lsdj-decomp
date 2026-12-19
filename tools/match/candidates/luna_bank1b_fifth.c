extern void DrawStringIndexed(unsigned char index) nonbanked;
extern const char TxtPctD1B[];
extern void DrawFormat(const char *format, unsigned int value) nonbanked;

void DrawDecimalField(unsigned char value) nonbanked {
    if (value < 10) DrawStringIndexed(0x30);
    DrawFormat(TxtPctD1B, value);
}
