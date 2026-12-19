extern unsigned char wInstrField;
extern unsigned char wInstrument;
extern unsigned char ReadInstrByte(unsigned char instrument, unsigned char field) nonbanked;
extern void ShowMessage(unsigned char *text) nonbanked;

/* Shared help strings immediately following the routine in bank 5. */
#define HelpEnv1 ((unsigned char *)0x6d25)
#define HelpEnv2 ((unsigned char *)0x6d72)
#define HelpEnv3 ((unsigned char *)0x6dbf)
#define HelpPan ((unsigned char *)0x6e0c)
#define HelpLength ((unsigned char *)0x6e21)
#define HelpVibrato ((unsigned char *)0x6e35)
#define HelpTranspose ((unsigned char *)0x6eb5)
#define HelpSlow ((unsigned char *)0x6ec7)
#define HelpTable ((unsigned char *)0x6ef1)
#define HelpLevel ((unsigned char *)0x6f21)
extern unsigned char HelpType[];
extern unsigned char HelpWidth[];
extern unsigned char HelpSweep[];
extern unsigned char HelpPu2Transpose[];
extern unsigned char HelpPulseDetune[];
extern unsigned char HelpDetune[];
extern unsigned char HelpWave[];
extern unsigned char HelpSynth[];
extern unsigned char HelpPlayMode[];
extern unsigned char HelpSpeed[];
extern unsigned char HelpSteps[];
extern unsigned char HelpLoopStart[];
extern unsigned char HelpKitLeft[];
extern unsigned char HelpKitRight[];
extern unsigned char HelpPitch[];
extern unsigned char HelpStart[];
extern unsigned char HelpSoundLength[];
extern unsigned char HelpLoop[];
extern unsigned char HelpRate[];
extern unsigned char HelpMix[];
extern unsigned char HelpNoiseMode[];
extern unsigned char HelpShape[];

void DrawInstrFieldHelp(unsigned char type) nonbanked {
    unsigned char *text = 0;

    if (wInstrField == 1)
        text = HelpType;
    else {
        switch (type) {
        case 0: /* Pulse */
            switch (wInstrField) {
            case 2: text = HelpEnv1; break;
            case 3: text = HelpEnv2; break;
            case 4: text = HelpEnv3; break;
            case 5: text = HelpWidth; break;
            case 6: text = HelpPan; break;
            case 7: text = HelpLength; break;
            case 8: text = HelpSweep; break;
            case 9: text = HelpVibrato; break;
            case 10: text = HelpTranspose; break;
            case 11: text = HelpPu2Transpose; break;
            case 12: text = HelpPulseDetune; break;
            case 13: text = HelpSlow; break;
            case 14: text = HelpTable; break;
            }
            break;
        case 1: /* Wave */
            switch (wInstrField) {
            case 2: text = HelpLevel; break;
            case 3: text = HelpPan; break;
            case 4: text = HelpVibrato; break;
            case 5: text = HelpTranspose; break;
            case 6: text = HelpDetune; break;
            case 7: text = HelpSlow; break;
            case 9:
                if (ReadInstrByte(wInstrument, 9) == 0)
                    text = HelpWave;
                else
                    text = HelpSynth;
                break;
            case 8: text = HelpPlayMode; break;
            case 10: text = HelpSpeed; break;
            case 11: text = HelpSteps; break;
            case 12: text = HelpLoopStart; break;
            case 13: text = HelpTable; break;
            }
            break;
        case 2: /* Kit */
            switch (wInstrField) {
            case 2: text = HelpKitLeft; break;
            case 3: text = HelpKitRight; break;
            case 4: text = HelpLevel; break;
            case 5: text = HelpPan; break;
            case 6: text = HelpVibrato; break;
            case 7: text = HelpPitch; break;
            case 8: case 9: text = HelpStart; break;
            case 10: case 11: text = HelpSoundLength; break;
            case 12: case 13: text = HelpLoop; break;
            case 14: text = HelpRate; break;
            case 15: text = HelpMix; break;
            case 16: text = HelpTable; break;
            }
            break;
        case 3: /* Noise */
            switch (wInstrField) {
            case 2: text = HelpEnv1; break;
            case 3: text = HelpEnv2; break;
            case 4: text = HelpEnv3; break;
            case 5: text = HelpPan; break;
            case 6: text = HelpLength; break;
            case 7: text = HelpNoiseMode; break;
            case 8: text = HelpShape; break;
            case 9: text = HelpTranspose; break;
            case 10: text = HelpSlow; break;
            case 11: text = HelpTable; break;
            }
            break;
        }
    }
    if (!text)
        return;
    ShowMessage(text);
}
