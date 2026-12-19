/* Bank $1D: DrawSynthDistField. */
extern char TxtClip[];
extern char TxtFold1D[];
extern char TxtWrap1D[];
extern void DrawString(char *text) nonbanked;

void DrawSynthDistField(unsigned char dist) nonbanked {
    switch (dist) {
    case 0: DrawString(TxtClip); break;
    case 1: DrawString(TxtFold1D); break;
    case 2: DrawString(TxtWrap1D); break;
    }
}
