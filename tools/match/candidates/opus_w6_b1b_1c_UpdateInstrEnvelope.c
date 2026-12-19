extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void ComputeEnvelope(void) nonbanked;
extern void UpdateEnvSprites(void) nonbanked;

void UpdateInstrEnvelope(void) nonbanked {
    switch (ReadCurInstrByte(0)) {
    case 1:
    case 2:
        return;
    default:
        ComputeEnvelope();
        UpdateEnvSprites();
    }
}
