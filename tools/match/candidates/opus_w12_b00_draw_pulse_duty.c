extern void DrawString(const char *text) nonbanked;

void DrawPulseDuty(unsigned char duty) nonbanked {
    const char *text = "ef";

    switch (duty & 3) {
    case 0:
        text = "ad";
        break;
    case 1:
        text = "bd";
        break;
    case 2:
        text = "cd";
        break;
    }
    DrawString(text);
}
