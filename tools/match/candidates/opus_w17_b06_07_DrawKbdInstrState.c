extern unsigned char wKbdChanState[];
extern unsigned char wKbdArmed;
extern unsigned char wKbdInstrument;
extern unsigned char wKbdHeldNote_p1;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char ReadInstrByte(unsigned char instrument, unsigned char field) nonbanked;
extern void DrawStringIndexed(unsigned char value) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;

void DrawKbdInstrState(void) nonbanked {
    wKbdChanState[0] = 0;
    wKbdChanState[1] = 0;
    wKbdChanState[2] = 1;
    wKbdChanState[3] = 0;
    wKbdArmed = 0;
    if (wKbdInstrument < 0x40) {
        switch (ReadInstrByte(wKbdInstrument, 0)) {
        case 0:
            wKbdChanState[2] = 0;
            switch (wKbdHeldNote_p1) {
            case 0:
                wKbdChanState[0] = 1;
                wKbdChanState[1] = 0;
                break;
            case 1:
                wKbdChanState[0] = 0;
                wKbdChanState[1] = 1;
                break;
            case 2:
                wKbdChanState[1] = wKbdChanState[0] = 1;
                break;
            }
            break;
        case 2:
            wKbdArmed = 1;
            break;
        case 3:
            wKbdChanState[2] = 0;
            break;
        }
    }
    wVramCursor = 0x9991;
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawStringIndexed('I');
    DrawHexByte(wKbdInstrument);
}
