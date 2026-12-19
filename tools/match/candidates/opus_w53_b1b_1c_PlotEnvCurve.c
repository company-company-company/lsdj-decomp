/* Fill skipped columns, then raise the endpoint to the larger signed level. */
extern unsigned char wEnvPlotX;
#define wDecompBuf ((signed char *)0xda00)
extern void DebugTrap(void) nonbanked;

void PlotEnvCurve(unsigned char x, signed char y) nonbanked {
    unsigned char column;
    if (x > 63)
        x = 63;
    while ((column = wEnvPlotX + 1) < x) {
        wEnvPlotX = column;
        if (column >= 64)
            DebugTrap();
        column = wEnvPlotX;
        wDecompBuf[column] = y;
    }
    column = x;
    if (wDecompBuf[column] < y)
        wDecompBuf[column] = y;
    wEnvPlotX = x;
}
