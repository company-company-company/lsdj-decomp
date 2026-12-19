/* PrelistenCursorRow: start prelisten playback of the phrase row under the cursor. */

extern unsigned char wPrelisten;
extern unsigned char wCursorMode;
extern char wPhraseRow;
extern unsigned char wLiveStartCol;
extern unsigned char wLiveMode;
extern unsigned char wSavedLiveMode;
extern unsigned char wPlayMode;
extern unsigned char wSyncMode;
extern unsigned char wSongCol;
extern unsigned char PhraseStepPtr(unsigned char row) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void SyncSetSendMode(void) nonbanked;
extern void StopPlayback(void);

void PrelistenCursorRow(void) nonbanked {
    if (!wPrelisten)
        return;
    if (wCursorMode == 4)
        return;
    if (!PhraseStepPtr(wPhraseRow))
        return;
    if (wLiveStartCol != 0xff) {
        FarCall(2, (unsigned int)StopPlayback);
        wLiveMode = wSavedLiveMode;
    }
    if (wPlayMode)
        return;
    switch (wSyncMode) {
    case 0: case 1: case 5:
        break;
    default:
        return;
    }
    wSavedLiveMode = wLiveMode;
    wLiveMode = 0;
    wLiveStartCol = wSongCol;
    if (wSyncMode == 1)
        SyncSetSendMode();
    FarCall(2, (unsigned int)StopPlayback);
}
