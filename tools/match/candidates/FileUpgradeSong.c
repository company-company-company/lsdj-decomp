extern unsigned int wVramCursor;
extern const char TxtUpgrading[];
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void FileUpgradeClearRange(void) nonbanked;
extern void FileUpgradeV17b(void) nonbanked;
extern void FileUpgradeV0(void) nonbanked;
extern void FileUpgradeV1(void) nonbanked;
extern void FileUpgradeV2(void) nonbanked;
extern void FileUpgradeV3(void) nonbanked;
extern void FileUpgradeV4(void) nonbanked;
extern void FileUpgradeV5(void) nonbanked;
extern void FileUpgradeV6(void) nonbanked;
extern void FileUpgradeV7(void) nonbanked;
extern void FileUpgradeV8(void) nonbanked;
extern void FileUpgradeV9(void) nonbanked;
extern void FileUpgradeV10(void) nonbanked;
extern void FileUpgradeV11(void) nonbanked;
extern void FileUpgradeV12(void) nonbanked;
extern void FileUpgradeV13(void) nonbanked;
extern void FileUpgradeV14(void) nonbanked;
extern void FileUpgradeV15(void) nonbanked;
extern void FileUpgradeV16(void) nonbanked;
extern void FileUpgradeV17(void) nonbanked;
extern void FileUpgradeV18(void) nonbanked;
extern void FileUpgradeV19(void) nonbanked;
extern void FileUpgradeV21(void) nonbanked;

void FileUpgradeSong(void) nonbanked {
    unsigned char version = ReadSongByte(3, (unsigned char *)0xbfff);
    if (version >= 0x16)
        return;
    wVramCursor = 0x98e2;
    DrawString(TxtUpgrading);
    for (; version < 0x16; version++) {
        switch (version) {
        case 0:
            FileUpgradeV0();
            break;
        case 1:
            FileUpgradeV1();
            break;
        case 2:
            FileUpgradeV2();
            break;
        case 3:
            FileUpgradeV3();
            break;
        case 4:
            FileUpgradeV4();
            break;
        case 5:
            FileUpgradeV5();
            break;
        case 6:
            FileUpgradeV6();
            break;
        case 7:
            FileUpgradeV7();
            break;
        case 8:
            FileUpgradeV8();
            break;
        case 9:
            FileUpgradeV9();
            break;
        case 10:
            FileUpgradeV10();
            break;
        case 11:
            FileUpgradeV11();
            FileUpgradeClearRange();
            break;
        case 12:
            FileUpgradeV12();
            break;
        case 13:
            FileUpgradeV13();
            break;
        case 14:
            FileUpgradeV14();
            break;
        case 15:
            FileUpgradeV15();
            break;
        case 16:
            FileUpgradeV16();
            break;
        case 17:
            FileUpgradeV17();
            FileUpgradeV17b();
            break;
        case 18:
            FileUpgradeV18();
            break;
        case 19:
            FileUpgradeV19();
            break;
        case 21:
            FileUpgradeV21();
            break;
        }
    }
    WriteSongByte(3, (unsigned char *)0xbfff, 0x16);
}
