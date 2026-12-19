extern unsigned char TableCol;

unsigned char TableInputFlag(unsigned char input) nonbanked {
    switch (input) {
    case 4:
        return 1;
    case 0x0a:
        return !(TableCol == 2);
    default:
        return 0;
    }
}
