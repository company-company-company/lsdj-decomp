extern void DrawByte(unsigned char value) nonbanked;
extern void DrawStringIndexed(unsigned char index) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;

void DrawTableEnv(unsigned char value) nonbanked {
    if ((value & 15) == 15) {
        DrawByte(value >> 4);
        DrawStringIndexed(0x48);
    } else {
        DrawHexByte(value);
    }
}
