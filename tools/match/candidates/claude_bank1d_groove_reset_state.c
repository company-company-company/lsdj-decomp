/* Bank $1D: GrooveResetState. */
extern unsigned char wGrooveCacheValid;
extern unsigned char wGrooveStepCache[16];
extern void WriteGrooveByte(unsigned char step, unsigned char value) nonbanked;

void GrooveResetState(void) nonbanked {
    unsigned char step;

    wGrooveCacheValid = 0;
    for (step = 0; step != 0x10; step++)
        WriteGrooveByte(step, wGrooveStepCache[step]);
}
