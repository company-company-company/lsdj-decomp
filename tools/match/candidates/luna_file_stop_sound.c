/* Bank 1C $5098-$50B2: stop playback before file operations. */
extern void SetInterruptEnable(unsigned char value) nonbanked;
extern void FileClearChanState(void) nonbanked;
extern volatile sfr unsigned char rIE, rAUDENA;
extern unsigned char wPlayMode;

void FileStopSound(void) nonbanked {
    unsigned char enabled = rIE & 0xfb;
    SetInterruptEnable(enabled);
    wPlayMode = 0;
    rAUDENA = 0;
    FileClearChanState();
}
