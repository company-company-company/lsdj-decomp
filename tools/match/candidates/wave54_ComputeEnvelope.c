/* Draw the three envelope stages using the rate table at $300C. */
extern unsigned int GetInstrEnvBytes(void) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern const unsigned char EnvRates[];
extern unsigned char wDecompBuf[];
extern void MemSet(void *dest, unsigned char value, unsigned int size) nonbanked;
extern void PlotEnvCurve(unsigned char x, unsigned char y) nonbanked;
extern unsigned int DivU16(unsigned int numerator, unsigned int denominator) nonbanked;
extern void OrBitsIntoDaBuffer(void) nonbanked;
extern void UploadTilesToVram(void) nonbanked;

void ComputeEnvelope(void) nonbanked {
    unsigned int elapsed = 0;
    unsigned int scale = GetInstrEnvBytes();
    unsigned char first = ReadCurInstrByte(1);
    unsigned char level = first >> 4;
    unsigned char attack = EnvRates[first & 15];
    unsigned char second, middle, decay, third, end, release;

    if (scale <= 499u)
        scale = 500;
    scale >>= 3;
    MemSet(wDecompBuf, 0, 192);
    PlotEnvCurve(0, level);
    if (attack) {
        second = ReadCurInstrByte(9);
        middle = second >> 4;
        decay = EnvRates[second & 15];
        do {
            elapsed += attack;
            PlotEnvCurve(DivU16(elapsed << 3, scale), level);
            if (level > middle)
                --level;
            else if (level < middle)
                ++level;
        } while (level != middle);
        if (decay) {
            third = ReadCurInstrByte(10);
            end = third >> 4;
            release = EnvRates[third & 15];
            do {
                elapsed += decay;
                PlotEnvCurve(DivU16(elapsed << 3, scale), level);
                if (level > end)
                    --level;
                else if (level < end)
                    ++level;
            } while (level != end);
            if (release) {
                while (level) {
                    elapsed += release;
                    PlotEnvCurve(DivU16(elapsed << 3, scale), level);
                    --level;
                }
            }
        }
    }
    PlotEnvCurve(DivU16(elapsed << 3, scale), level);
    PlotEnvCurve(63, level);
    OrBitsIntoDaBuffer();
    UploadTilesToVram();
}
