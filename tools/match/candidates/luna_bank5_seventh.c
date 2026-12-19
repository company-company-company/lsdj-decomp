extern void ClearSpriteY(unsigned char sprite) nonbanked;
extern void SetSpriteY(unsigned char sprite, unsigned char value) nonbanked;
extern unsigned char wPlayMode, wSongCol, wTable;
extern unsigned char ActiveTables[], StepModes[], TableStates[];
extern unsigned int StepPointers[];
extern unsigned char CurrentValues[], ValueIndices[], SavedValues[];

void TableScreenUpdate(void) nonbanked {
    unsigned char y0 = 0xff;
    unsigned char y1, y2;
    unsigned char mode;
    if (!wPlayMode || wTable != ActiveTables[wSongCol]) {
        ClearSpriteY(0);
        ClearSpriteY(1);
        ClearSpriteY(2);
        return;
    }
    mode = StepModes[wSongCol];
    switch (mode) {
    case 0:
        y0 = StepPointers[wSongCol] & 15;
        break;
    case 0xff:
        break;
    default:
        y0 = (StepPointers[wSongCol] - 1) & 15;
        break;
    }
    if (TableStates[wSongCol] == 0xff) {
        unsigned char index = ValueIndices[wSongCol];
        y1 = SavedValues[index];
        index += 0x40;
        y2 = SavedValues[index];
    } else {
        y1 = CurrentValues[wSongCol];
        y2 = CurrentValues[(unsigned char)(wSongCol + 4)];
    }
    SetSpriteY(0, y0);
    SetSpriteY(1, y1);
    SetSpriteY(2, y2);
}
