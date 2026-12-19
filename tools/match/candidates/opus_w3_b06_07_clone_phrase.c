extern unsigned char wCurrentScreen;
extern char TxtClonedPhrase[];
extern void ShowMessage(char *text) nonbanked;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;

void ClonePhraseAtCursor(unsigned char source, unsigned char destination) nonbanked {
    unsigned int srcNotes, dstNotes, srcInstrs, dstInstrs;
    unsigned int srcFx, dstFx, srcFxVals, dstFxVals;
    unsigned int src = (unsigned int)source << 4;
    unsigned int dst = (unsigned int)destination << 4;
    unsigned char value;
    unsigned char i;

    if (wCurrentScreen == 3)
        ShowMessage(TxtClonedPhrase);
    if (source == 0xff)
        DebugTrap();
    if (destination == 0xff)
        DebugTrap();
    srcNotes = (unsigned int)0xa000 + src;
    srcInstrs = (unsigned int)0xb000 + src;
    srcFx = (unsigned int)0xa000 + src;
    srcFxVals = (unsigned int)0xaff0 + src;
    dstNotes = (unsigned int)0xa000 + dst;
    dstInstrs = (unsigned int)0xb000 + dst;
    dstFx = (unsigned int)0xa000 + dst;
    dstFxVals = (unsigned int)0xaff0 + dst;
    for (i = 0; i < 0x10; i++) {
        value = ReadSongByte(0, srcNotes++);
        WriteSongByte(0, dstNotes++, value);
        value = ReadSongByte(3, srcInstrs++);
        WriteSongByte(3, dstInstrs++, value);
        value = ReadSongByte(2, srcFx++);
        WriteSongByte(2, dstFx++, value);
        value = ReadSongByte(2, srcFxVals++);
        WriteSongByte(2, dstFxVals++, value);
    }
}
