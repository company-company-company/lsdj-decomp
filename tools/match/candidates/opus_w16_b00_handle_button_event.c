extern unsigned char wButtons;
extern unsigned char wSelectHeld;
extern unsigned char wAHeld;
extern unsigned char wBHeld;
extern unsigned char HandleInputCombos(void) nonbanked;
extern unsigned char DispatchScreenInput(void) nonbanked;

unsigned char HandleButtonEvent(void) nonbanked {
    unsigned char combo, screen;

    switch (wButtons) {
    case 0x40:
        wSelectHeld = 1;
        break;
    case 0x10:
        wAHeld = 1;
        break;
    case 0x20:
        wBHeld = 1;
        break;
    }
    combo = HandleInputCombos();
    screen = DispatchScreenInput();
    combo |= screen;
    return combo;
}
