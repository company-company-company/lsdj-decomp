extern void CopyInstrName(void), ClearMessageBar(void);
extern unsigned char wKbdInstrument;
extern unsigned char wNameEditBuf[];
extern unsigned char wSampleNoteString[7];

/* The keyboard fallback uses the shared name buffer (constants/ram.inc).
 * Its three-character instrument number is followed by two spaces. */
#define SAMPLE_NOTE_BUFFER ((unsigned char *)0xc43a)
#define INSTR_LABEL_PADDING (SAMPLE_NOTE_BUFFER + 3)

extern unsigned char SongHexDigit(unsigned char value) nonbanked;
extern void DrawKbdInstrState(void) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address,
                       unsigned char value) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;

void DrawKbdInstrName(void) nonbanked {
    unsigned char index;

    DrawKbdInstrState();
    FarCallArg(1, (unsigned int)CopyInstrName, wKbdInstrument);
    if (wNameEditBuf[0]) {
        for (index = 0; index < 5; ++index) {
            wSampleNoteString[index] = wNameEditBuf[index] ? wNameEditBuf[index] : ' ';
        }
    } else {
        wSampleNoteString[0] = 'I';
        wSampleNoteString[1] = SongHexDigit((unsigned char)(wKbdInstrument >> 4));
        wSampleNoteString[2] = SongHexDigit((unsigned char)(wKbdInstrument & 0x0f));
        INSTR_LABEL_PADDING[0] = ' ';
        INSTR_LABEL_PADDING[1] = ' ';
    }
    FarCall(1, (unsigned int)ClearMessageBar);
}
