extern volatile sfr unsigned char hGameboyType;
extern volatile sfr unsigned char rVBK;
extern volatile sfr unsigned char rSTAT;
extern void ApplyColorSet(void) nonbanked;
extern void ClearOamBuffer(void) nonbanked;
extern void UiLoadHwTables(void) nonbanked;

void UiInitScreen(void) nonbanked {
    ApplyColorSet();
    ClearOamBuffer();
    UiLoadHwTables();
}

void UiClearBgMap(void) nonbanked {
    unsigned char *p = (unsigned char *)0x9800;
    if (hGameboyType) {
        rVBK = 1;
        while (p != (unsigned char *)0x9a40) {
            while (rSTAT & 0x02)
                ;
            *p = 0;
            p++;
        }
        rVBK = 0;
    }
}
