extern unsigned char wChanCmdVal[], wChanCmd[], wCmdValues[], wCommands[];
extern unsigned char SndBank0Call6479(unsigned char range) nonbanked;

unsigned char SndClearVoicePairs(unsigned char dest, unsigned char src) nonbanked {
    wChanCmdVal[dest] = wCmdValues[src]
        + (SndBank0Call6479(wChanCmdVal[dest] >> 4) << 4)
        + SndBank0Call6479(wChanCmdVal[dest] & 15);
    return wChanCmd[dest] = wCommands[src];
}
