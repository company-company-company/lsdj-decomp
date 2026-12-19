extern volatile unsigned char wRedrawPending;
extern unsigned char wFullRedrawTimer;
extern unsigned char wPartialRedrawDone;
extern unsigned char wCurrentScreen;
extern volatile sfr unsigned char hCurrentBank;
extern volatile unsigned char romBank;
extern void PhraseScreenUpdate(void) nonbanked;
extern void GrooveScreenUpdate(void) nonbanked;
extern void TableScreenUpdate(void) nonbanked;
extern void ChainScreenUpdate(void) nonbanked;
extern void SongScreenUpdate(void) nonbanked;
extern void DrawShadowDigit(void) nonbanked;
extern void DrawSyncStatus(void) nonbanked;

#define SELECT_BANK(n) do { hCurrentBank = (n); romBank = (n); } while (0)

void ScreenUpdateDispatch(void) nonbanked {
    if (wRedrawPending) {
        if (--wFullRedrawTimer && !wPartialRedrawDone)
            return;
        wFullRedrawTimer = 32;
    }
    wPartialRedrawDone = 0;
    switch (wCurrentScreen) {
    case 1:
        SELECT_BANK(0x1f);
        PhraseScreenUpdate();
        break;
    case 2:
        SELECT_BANK(0x1d);
        GrooveScreenUpdate();
        break;
    case 5:
        SELECT_BANK(5);
        TableScreenUpdate();
        break;
    case 3:
        SELECT_BANK(6);
        ChainScreenUpdate();
        break;
    case 4:
        SELECT_BANK(7);
        SongScreenUpdate();
        break;
    }
    if (!wRedrawPending) {
        if (wCurrentScreen != 7 && wCurrentScreen != 8 && wCurrentScreen != 9 && wCurrentScreen != 13 && wCurrentScreen != 14) {
            SELECT_BANK(6);
            DrawShadowDigit();
            DrawSyncStatus();
        }
    }
}
