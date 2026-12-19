/* Bank 06 chain-screen cell and play-cursor helpers (screen idx 3). */

extern unsigned char wPlayMode, wSongCol, wChain, wChainRow, wChainCol;
extern volatile unsigned char hGameboyType;
extern unsigned char wSongTableC0E0[4];   /* per-channel playing flag */
extern unsigned char wSongTableC170[4];   /* per-channel playing chain */
extern unsigned char wSongTableC17C[4];   /* per-channel chain row */
extern unsigned char wChainColTable[2];

extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;
extern void SetSpriteY(unsigned char sprite, unsigned char row) nonbanked;
extern void ClearSpriteY(unsigned char sprite) nonbanked;

void ChainScreenUpdate(void) nonbanked {
    if ((wPlayMode == 4 || wPlayMode == 3) && wSongTableC0E0[wSongCol]
        && wChain == wSongTableC170[wSongCol])
        SetSpriteY(0, wSongTableC17C[wSongCol]);
    else
        ClearSpriteY(0);
}

void ChainDrawCellHw(void) nonbanked {
    unsigned char palette = hGameboyType ? 3 : 2;
    unsigned char row = wChainRow + 2;
    unsigned char x = wChainColTable[wChainCol];

    DrawTextField(x, row, 2, palette);
}
