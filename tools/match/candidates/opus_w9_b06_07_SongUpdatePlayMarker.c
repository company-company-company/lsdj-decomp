extern unsigned char wPlayMarkerTimer, wSongScroll;
extern unsigned char wChanNextSongRow[], wChanSongRow[], wChanActive[];
extern unsigned char wMarkerSpeed[], wMarkerBlink[];
extern volatile unsigned char hGameboyType;
extern void SetSpriteY(unsigned char sprite, unsigned char row) nonbanked;
extern void SetSpriteAttr(unsigned char sprite, unsigned char attr) nonbanked;
extern void ClearSpriteY(unsigned char sprite) nonbanked;
extern void SetSpriteTile3(unsigned char sprite) nonbanked;
extern void SetSpriteTile4(unsigned char sprite) nonbanked;
extern unsigned char IsBookmarked(unsigned char row) nonbanked;

void SongUpdatePlayMarker(void) nonbanked {
    unsigned char i;
    wPlayMarkerTimer++;
    for (i = 0; i < 4; ++i) {
        unsigned char next = wChanNextSongRow[i];
        unsigned char row = wChanSongRow[i];
        unsigned char visible = wPlayMarkerTimer & (wMarkerSpeed[i] ? 4 : 8);
        if (next != 0xff && visible) {
            unsigned char y = next - wSongScroll;
            SetSpriteY(i + 4, y);
            if (hGameboyType)
                SetSpriteAttr(i + 4, IsBookmarked(next));
        } else {
            ClearSpriteY(i + 4);
        }
        if (!wChanActive[i]) {
            ClearSpriteY(i);
            continue;
        }
        if (next == row) {
            ClearSpriteY(i);
            continue;
        }
        if (wMarkerBlink[i]) {
            if (visible)
                SetSpriteTile4(i);
            else {
                ClearSpriteY(i);
                continue;
            }
        } else {
            SetSpriteTile3(i);
        }
        SetSpriteY(i, row - wSongScroll);
        if (hGameboyType)
            SetSpriteAttr(i, IsBookmarked(row));
    }
}
