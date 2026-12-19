extern unsigned char wWavLevel;

void SndTableEnvDispatch(unsigned char delta) nonbanked {
    if (delta) {
        wWavLevel &= 0x60;
        if (delta & 0x80) {
            while (delta && wWavLevel) {
                wWavLevel += 0x20;
                wWavLevel &= 0x60;
                delta += 0x10;
            }
        } else {
            while (delta && wWavLevel != 0x20) {
                wWavLevel += 0xe0;
                wWavLevel &= 0x60;
                delta -= 0x10;
            }
        }
    }
}
