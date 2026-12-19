extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;
extern int wBank1EWords[32];

void LoadBank1EBlock(signed char *source) nonbanked {
    unsigned char saved = hCurrentBank;
    unsigned char i;
    unsigned char value;

    hCurrentBank = 0x1e;
    romBank = 0x1e;
    for (i = 0; i < 0x20; i++) {
        value = *source;
        if (value & 0x80) {
            wBank1EWords[i] = (signed char)(value & 0xff);
            wBank1EWords[i] |= 0xff00;
        } else {
            wBank1EWords[i] = (signed char)value;
        }
        source++;
    }
    hCurrentBank = saved;
    romBank = saved;
}
