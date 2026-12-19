/* Bank 06 wave-screen selection range helper. */

extern unsigned char wWaveCursor, wWaveSelStart, wCursorMode;

/* Store the selected frame range [*first, *second) (a single frame when no
 * selection is active). */
void ChainWriteCursorPair(unsigned char *first, unsigned char *second) nonbanked {
    *first = wWaveCursor;
    *second = wWaveCursor;
    if (wCursorMode == 4) {
        if (wWaveSelStart < wWaveCursor)
            *first = wWaveSelStart;
        else
            *second = wWaveSelStart;
    }
    ++*second;
}
