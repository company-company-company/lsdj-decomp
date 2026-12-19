extern volatile sfr unsigned char hFxValue;
extern volatile sfr unsigned char hSoundCh;
extern unsigned char wChanVibShapePu2Hi;
extern unsigned char wFxCommand_p1;
extern void ApplyPitchBend(void) nonbanked;

void FxCmd_P(void) nonbanked {
    unsigned char *shape;
    if (hSoundCh == 3) {
        shape = &wChanVibShapePu2Hi;
        *shape = hFxValue;
        wFxCommand_p1 = 1;
    } else {
        ApplyPitchBend();
    }
}
