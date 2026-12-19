/* Bank $1D: GrooveBuildCache. */
extern unsigned char wGrooveCacheValid;
extern unsigned char * volatile wGrooveCachePtr;
extern unsigned char wGrooveStepCache[16];
extern unsigned char ReadGrooveStep(unsigned char step) nonbanked;

void GrooveBuildCache(void) nonbanked {
    unsigned char step;
    unsigned char value;

    if (!wGrooveCacheValid) {
        wGrooveCacheValid = 1;
        for (step = 0; step != 0x10; step++) {
            wGrooveCachePtr = &wGrooveStepCache[step];
            value = ReadGrooveStep(step);
            *wGrooveCachePtr = value;
        }
    }
}
