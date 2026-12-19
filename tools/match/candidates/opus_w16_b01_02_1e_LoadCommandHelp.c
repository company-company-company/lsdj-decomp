extern unsigned int wVramCursor;
extern unsigned char wCurrentScreen, wSongCol;
extern const char HelpBPhrase[], HelpBTable[], HelpHPhrase[], HelpHTable[];
extern const char HelpFWave[], HelpF[], HelpSWave[], HelpSNoise[], HelpS[], HelpWWave[], HelpW[];
extern const char *CommandHelp[];
extern void DebugTrap(void) nonbanked;
extern void ShowMessage(unsigned int text) nonbanked;

void LoadCommandHelp(unsigned char command) nonbanked {
    unsigned int saved = wVramCursor;
    const char *help;
    if (!command)
        return;
    if (command > 19)
        DebugTrap();
    switch (command) {
    case 2:
        help = wCurrentScreen == 1 ? HelpBPhrase : HelpBTable;
        break;
    case 8:
        help = wCurrentScreen == 1 ? HelpHPhrase : HelpHTable;
        break;
    case 6:
        help = wSongCol == 2 ? HelpFWave : HelpF;
        break;
    case 15:
        switch (wSongCol) {
        case 2: help = HelpSWave; break;
        case 3: help = HelpSNoise; break;
        default: help = HelpS; break;
        }
        break;
    case 18:
        help = wSongCol == 2 ? HelpWWave : HelpW;
        break;
    default:
        help = CommandHelp[command];
    }
    ShowMessage((unsigned int)help);
    wVramCursor = saved;
}
