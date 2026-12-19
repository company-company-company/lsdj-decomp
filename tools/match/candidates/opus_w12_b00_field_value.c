extern unsigned char wSongCol;
extern void DrawString(const char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawPulseDuty(unsigned char duty) nonbanked;

static const char stereo[] = "LR";

void DrawFieldValue(unsigned char type, unsigned char value) nonbanked {
    const char *text;

    switch (type) {
    case 0:
        DrawString("--");
        break;
    case 0x12:
        if (wSongCol == 2)
            DrawHexByte(value);
        else
            DrawPulseDuty(value);
        break;
    case 0x0c:
        text = stereo;
        switch (value & 3) {
        case 0:
            text = "gh";
            break;
        case 1:
            text = "Lh";
            break;
        case 2:
            text = "gR";
            break;
        }
        DrawString(text);
        break;
    default:
        DrawHexByte(value);
    }
}
