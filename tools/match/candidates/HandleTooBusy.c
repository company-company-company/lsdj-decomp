extern volatile sfr unsigned char hCurrentBank;
extern volatile unsigned char romBank;
extern const char TxtTooBusy[];
extern void SndInitPlayState(void) nonbanked;
extern void ShowMessage(const char *text) nonbanked;

void HandleTooBusy(void) nonbanked {
    unsigned char saved = hCurrentBank;
    hCurrentBank = 2;
    romBank = 2;
    SndInitPlayState();
    hCurrentBank = 1;
    romBank = 1;
    ShowMessage(TxtTooBusy);
    hCurrentBank = saved;
    romBank = saved;
}
