extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern unsigned char KitExists(unsigned char kit) nonbanked;
extern void WriteKitNumber(unsigned char field, unsigned char kit) nonbanked;

void KitSelectEnsure(void) nonbanked {
    unsigned char pass = 0;

    while (pass < 2) {
        unsigned char field = pass ? 2 : 9;
        unsigned char kit = ReadCurInstrByte(field) & 0x3f;
        if (!KitExists(kit)) WriteKitNumber(field, 0);
        ++pass;
    }
}
