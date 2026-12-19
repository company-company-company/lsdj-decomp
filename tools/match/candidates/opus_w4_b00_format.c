/* GBDK passes each variadic argument at its declared width. */
#define NEXT_ARG(type) (*(type *)((args += sizeof(type)) - sizeof(type)))

extern void DrawStringIndexed(unsigned char digit) nonbanked;
extern void DrawNumber(unsigned int value, unsigned int base, unsigned char isSigned) nonbanked;
extern void DrawString(const char *text) nonbanked;

void DrawFormat(const char *format, ...) nonbanked {
    char *args = (char *)&format + sizeof(format);
    unsigned char ch;

    for (;;) {
        ch = *format;
        if (!ch)
            break;
        if (ch == '%') {
            switch (*++format) {
            case 'c':
                DrawStringIndexed(NEXT_ARG(unsigned char));
                break;
            case 'u':
                DrawNumber(NEXT_ARG(unsigned int), 10, 0);
                break;
            case 'd':
                DrawNumber(NEXT_ARG(unsigned int), 10, 1);
                break;
            case 'x':
                DrawNumber(NEXT_ARG(unsigned int), 16, 0);
                break;
            case 's':
                DrawString(NEXT_ARG(const char *));
                break;
            }
        } else {
            DrawStringIndexed(ch);
        }
        format++;
    }
}
