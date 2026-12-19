/* Bank $1D: GrooveScreenUpdate. */
extern unsigned char wGroove;
extern unsigned char wPlayMode;
extern unsigned char wSongCol;
extern unsigned char wChanGroove[4];
extern unsigned char wChanGrooveRow[4];
extern void SetSpriteY(unsigned char sprite, unsigned char row) nonbanked;
extern void ClearSpriteY(unsigned char sprite) nonbanked;

void GrooveScreenUpdate(void) nonbanked {
    if (wPlayMode && wGroove == wChanGroove[wSongCol])
        SetSpriteY(0, wChanGrooveRow[wSongCol]);
    else
        ClearSpriteY(0);
}
