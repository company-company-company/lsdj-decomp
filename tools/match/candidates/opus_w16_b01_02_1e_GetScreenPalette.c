extern unsigned char wCurrentScreen, wInstrument;
extern unsigned char PalPhrase[], PalGroove[], PalChain[], PalSong[], PalTable[];
extern unsigned char PalPulse[], PalWaveInstr[], PalKit[], PalNoise[], PalSpeech[];
extern unsigned char PalWave[], PalProject[], PalSynth[], PalWord[], PalFile[];
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;

unsigned char *GetScreenPalette(void) nonbanked {
    switch (wCurrentScreen) {
    case 1: return PalPhrase;
    case 2: return PalGroove;
    case 3: return PalChain;
    case 4: return PalSong;
    case 5: return PalTable;
    case 6:
        if (wInstrument < 64) {
            switch (ReadCurInstrByte(0)) {
            case 0: return PalPulse;
            case 1: return PalWaveInstr;
            case 2: return PalKit;
            case 3: return PalNoise;
            }
        } else {
            return PalSpeech;
        }
        return 0;
    case 8: return PalWave;
    case 9: return PalProject;
    case 10: return PalSynth;
    case 11: return PalSpeech;
    case 12: return PalWord;
    case 13: return PalFile;
    default: return 0;
    }
}
