extern unsigned char wWordEditRow;
extern void ChainDrawWaveCell(void) nonbanked;
extern void ChainDrawWaveCellHw(void) nonbanked;

void DrawWaveCellPair(void) nonbanked {
    if (wWordEditRow == 15)
        return;
    ChainDrawWaveCell();
    wWordEditRow++;
    ChainDrawWaveCellHw();
}
