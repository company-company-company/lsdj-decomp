extern unsigned char wSynthScreen;
extern int wSynthWaveSamples[32];
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

void SynthReadWaveSram(void) nonbanked {
    unsigned char index;
    unsigned int address;
    signed char sample;
    int value;

    index = 0;
    address = wSynthScreen;
    address = address << 4;
    address = (unsigned int)0xaf00 + address;
    while (index != 0x20) {
        sample = 0xff ^ ReadSongByte(3, address);
        value = (signed char)((sample & 0xf0) + 0x88);
        wSynthWaveSamples[index++] = value;
        value = (signed char)(((sample & 0x0f) << 4) + 0x88);
        wSynthWaveSamples[index++] = value;
        address++;
    }
}
