/* Bank $1F phrase-screen per-frame update (own unit so compiler-local
 * branch labels stay unique for fold_conditional_trampolines). */

extern unsigned char wLiveStartCol;
extern unsigned char wPlayMode;
extern unsigned char wSongCol;
extern unsigned char wPhrase;
extern unsigned char wChanPhrase[4];
extern unsigned char wChanPhraseRow[4];
extern void SetSpriteY(unsigned char sprite, unsigned char row) nonbanked;
extern void ClearSpriteY(unsigned char sprite) nonbanked;

void PhraseScreenUpdate(void) nonbanked {
    if (wLiveStartCol != 0xff) return;
    if (wPlayMode && wPhrase == wChanPhrase[wSongCol]) {
        SetSpriteY(0, wChanPhraseRow[wSongCol]);
    } else {
        ClearSpriteY(0);
    }
}
