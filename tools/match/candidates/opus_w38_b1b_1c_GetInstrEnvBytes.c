extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern const unsigned char EnvRates[];
extern unsigned int Abs16(int delta) nonbanked;

unsigned int GetInstrEnvBytes(void) nonbanked {
    unsigned int duration = 0;
    unsigned char first;
    signed char start;
    unsigned char attack, second;
    signed char middle;
    unsigned char decay, third;
    signed char end;
    unsigned char release;

    first = ReadCurInstrByte(1);
    start = first >> 4;
    attack = EnvRates[first & 15];
    if (attack) {
        second = ReadCurInstrByte(9);
        middle = second >> 4;
        decay = EnvRates[second & 15];
        duration = Abs16((signed char)(middle - start));
        if (!duration)
            duration = 1;
        duration *= attack;
        if (decay) {
            third = ReadCurInstrByte(10);
            end = third >> 4;
            release = EnvRates[third & 15];
            duration += (Abs16((signed char)(end - middle)) ?
                         Abs16((signed char)(end - middle)) : 1) * decay;
            duration += (int)end * release;
        }
    }
    return duration;
}
