extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern unsigned char KitExists(unsigned char kit) nonbanked;
extern void WriteKitNumber(unsigned char field, unsigned char kit) nonbanked;
extern unsigned char wInstrField;

unsigned char KitSelectPrev(void) nonbanked {
    unsigned char field = (wInstrField == 2) ? 2 : 9;
    unsigned char kit = ReadCurInstrByte(field) & 0x3f;
    unsigned char original = kit;
    for (;;) {
        if (kit == 0x3f) return original;
        ++kit;
        if (KitExists(kit)) {
            WriteKitNumber(field, kit);
            return kit;
        }
    }
}
