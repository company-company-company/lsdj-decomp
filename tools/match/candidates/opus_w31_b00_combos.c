extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;
#define SELECT_BANK(n) do { hCurrentBank = (n); romBank = (n); } while (0)

extern unsigned char wCurrentScreen;
extern unsigned char wBHeld;
extern unsigned char wButtons;
extern unsigned char wSongCol;
extern unsigned char wKbdActionCh;
extern unsigned char wSelectPal_p1;
extern unsigned char wCursorMode;
extern unsigned char wAPressEnabled;
extern sfr unsigned char hSoundCh;
extern unsigned char wChanModFlag[];
extern unsigned char wChanModType[];
extern unsigned char wChanMVolPending[];
extern void SndWritePanning(unsigned char pan) nonbanked;
extern void DrawAllChanStatus(void) nonbanked;

unsigned char HandleInputCombos(void) nonbanked {
    unsigned char changed, saved, channel, pending, selected, current;

    if (wCurrentScreen == 7 || wCurrentScreen == 8 || wCurrentScreen == 9
        || wCurrentScreen == 13 || wCurrentScreen == 14)
        return 0;
    if (wBHeld) {
        changed = 0;
        if (wButtons == 0x60) {
            wChanModType[wSongCol] = 0;
            changed = 1;
        } else if (wCurrentScreen == 4) {
            switch (wButtons) {
            case 0x22:
                wChanModType[wSongCol] = 1;
                changed = 1;
                break;
            case 0x21:
                wChanModType[wSongCol] = 2;
                changed = 1;
                break;
            }
        }
        if (changed) {
            hSoundCh = !(wKbdActionCh == 0xff) ? wKbdActionCh : wSongCol;
            if (!(wChanModFlag[hSoundCh] & 0x80)) {
                saved = wChanModFlag[hSoundCh];
                SELECT_BANK(2);
                SndWritePanning(wChanModType[hSoundCh]);
                wChanModFlag[hSoundCh] = saved | 0x80;
                SELECT_BANK(0x1f);
                DrawAllChanStatus();
                wSelectPal_p1 = 1;
            }
            return 1;
        }
    }
    if (wBHeld && wButtons == 0xa0) {
        SELECT_BANK(2);
        for (hSoundCh = 0; hSoundCh < 4; hSoundCh++) {
            if (wSongCol == hSoundCh)
                continue;
            current = hSoundCh;
            saved = wChanModFlag[current];
            if (wChanModType[current]) {
                wChanMVolPending[hSoundCh] = wChanModType[hSoundCh];
                wChanModType[hSoundCh] = 0;
            }
            SndWritePanning(0);
            wChanModFlag[hSoundCh] = saved | 0x80;
        }
        selected = hSoundCh = wSongCol;
        wChanModFlag[selected] = wChanModFlag[wSongCol] & 3;
        SndWritePanning(wChanModFlag[wSongCol]);
        SELECT_BANK(0x1f);
        DrawAllChanStatus();
        wSelectPal_p1 = 2;
        return 1;
    }
    if (wCursorMode == 4)
        return 0;
    if (wButtons == 0x20 && wSelectPal_p1) {
        if (wSelectPal_p1 == 1 || wAPressEnabled) {
            channel = !(wKbdActionCh == 0xff) ? wKbdActionCh : wSongCol;
            wChanModFlag[channel] &= 3;
            wChanModType[channel] = 0;
            wChanMVolPending[channel] = 0;
            hSoundCh = channel;
            SELECT_BANK(2);
            SndWritePanning(wChanModFlag[hSoundCh]);
        } else {
            for (hSoundCh = 0; hSoundCh < 4; hSoundCh++) {
                if (wSongCol == hSoundCh)
                    continue;
                pending = wChanMVolPending[hSoundCh];
                if (pending)
                    wChanModType[hSoundCh] = pending;
                else {
                    unsigned char ch = hSoundCh;
                    wChanModFlag[ch] = ((const unsigned char *)wChanModFlag)[ch] & 3;
                }
                SELECT_BANK(2);
                SndWritePanning(wChanModFlag[hSoundCh]);
            }
        }
        SELECT_BANK(0x1f);
        DrawAllChanStatus();
    }
    return 0;
}
