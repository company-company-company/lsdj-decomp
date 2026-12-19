/* Bank 06 per-channel playing-note cell (right-hand status column). */

extern unsigned char wSndUpdateFlags, wKit1Bank, wKit2Bank;
extern unsigned char wNoteTranspose;
extern unsigned char wNoiNote[1];
extern char wSampleNoteString[];

extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void ReadKitSampleName(unsigned char kit, unsigned char sample) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawChainCell(unsigned char channel, unsigned char note) nonbanked;

void DrawKitSampleNames(unsigned char channel, unsigned char note) nonbanked {
    char character;

    GetTilemapAddr(0x11, channel + 6);
    if (wSndUpdateFlags && channel == 2) {
        /* Kit mode on the wave channel: show the playing sample name. */
        wSampleNoteString[0] = 0;
        if (note & 0xf0)
            ReadKitSampleName(wKit1Bank, note >> 4);
        else
            ReadKitSampleName(wKit2Bank, note & 0x0f);
        if ((character = wSampleNoteString[1]) == '-')
            wSampleNoteString[1] = ' ';
        if ((character = wSampleNoteString[2]) == '-')
            wSampleNoteString[2] = ' ';
        DrawString(wSampleNoteString);
    } else {
        if (channel != 1) {
            if (channel == 3) {
                DrawChainCell(3, wNoiNote[0] + 1);
                return;
            }
        } else {
            note += wNoteTranspose;
        }
        if (note <= 0x6c)
            DrawChainCell(channel, note);
    }
}
