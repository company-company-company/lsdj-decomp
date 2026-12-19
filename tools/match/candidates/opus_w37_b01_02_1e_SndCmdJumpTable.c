extern sfr unsigned char hSoundCh;
extern unsigned char wChanCmdVal[], wChanEnv[], wWavLevel;
extern unsigned char wEnvStagePu1, wEnvSpeedPu1, wEnvStagePu2, wEnvSpeedPu2;
extern unsigned char wEnvStageNoi, wEnvSpeedNoi;

unsigned char SndCmdJumpTable(void) nonbanked {
    unsigned char value = wChanCmdVal[hSoundCh];
    switch (hSoundCh) {
    case 0:
        wEnvStagePu1 = 0;
        wEnvSpeedPu1 = 0;
        break;
    case 1:
        wEnvStagePu2 = 0;
        wEnvSpeedPu2 = 0;
        break;
    case 2:
        value <<= 4;
        wWavLevel = (unsigned char)~(value * 2) + 1;
        return 0;
    case 3:
        wEnvStageNoi = 0;
        wEnvSpeedNoi = 0;
        break;
    }
    wChanEnv[hSoundCh] = value >> 4;
    return 5;
}
