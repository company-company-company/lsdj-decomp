extern unsigned char wPlayMode, wSongCol, wTable, wChanTable[];
extern unsigned char wChanStepCountdown[], wChanTableStep[], wChanInstr[];
extern unsigned char wChanPitchSlots[], wChanTableRow1[];
extern unsigned int wPhraseNotePtr[];
extern void ClearSpriteY(unsigned char sprite) nonbanked;
extern void SetSpriteY(unsigned char sprite, unsigned char row) nonbanked;

void TableScreenUpdate(void) nonbanked {
    unsigned char row = 0xff, first, second, instrument;
    if (!wPlayMode || wTable != wChanTable[wSongCol]) {
        ClearSpriteY(0);
        ClearSpriteY(1);
        ClearSpriteY(2);
        return;
    }
    switch (wChanStepCountdown[wSongCol]) {
    case 0:
        row = wPhraseNotePtr[wSongCol] & 15;
        break;
    case 0xff:
        break;
    default:
        row = (wPhraseNotePtr[wSongCol] - 1) & 15;
    }
    if (wChanTableStep[wSongCol] == 0xff) {
        instrument = wChanInstr[wSongCol];
        first = wChanPitchSlots[instrument];
        second = wChanPitchSlots[instrument + 64];
    } else {
        first = wChanTableRow1[wSongCol];
        second = wChanTableRow1[wSongCol + 4];
    }
    SetSpriteY(0, row);
    SetSpriteY(1, first);
    SetSpriteY(2, second);
}
