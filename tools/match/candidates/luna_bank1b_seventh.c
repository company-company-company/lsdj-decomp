extern unsigned char wPrelisten;
extern unsigned char ProjSyncModeIs015(void) nonbanked;
extern void DrawString(char *text) nonbanked;
extern char TxtOn1B[], TxtOff1B[], TxtNA[];

void DrawPrelistenField(void) nonbanked {
    char *text;

    if (ProjSyncModeIs015()) {
        if (wPrelisten) text = TxtOn1B;
        else text = TxtOff1B;
        DrawString(text);
    } else DrawString(TxtNA);
}
