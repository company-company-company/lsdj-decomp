/* Copy the current synth's 16 parameter bytes and 256 waveform bytes into
 * the first free slot. SetInstrLen3 in the inherited map is an inner label. */
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern unsigned char ShowOutOfSynths(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;
extern void WriteCurrentInstrByte(unsigned char offset, unsigned char value) nonbanked;
extern void ShowMessage(unsigned char *text) nonbanked;
extern unsigned char TxtClonedSynth[];

void SetInstrLen2(void) nonbanked {
    unsigned char old_slot = ReadCurInstrByte(3) >> 4;
    unsigned char new_slot = ShowOutOfSynths();
    unsigned char index;
    unsigned int source;
    unsigned int destination;
    if (new_slot == 0xff) return;
    for (index = 0; index < 16; ++index) {
        unsigned char value = ReadSongByte(1, (unsigned int)0xbeb2 + (old_slot << 4) + index);
        WriteSongByte(1, (unsigned int)0xbeb2 + (new_slot << 4) + index, value);
    }
    index = 0;
    source = old_slot;
    source <<= 8;
    source |= 0xa000U;
    destination = new_slot;
    destination <<= 8;
    destination |= 0xa000U;
    do {
        unsigned char value = ReadSongByte(3, source++);
        WriteSongByte(3, destination++, value);
    } while (++index);
    WriteCurrentInstrByte(3, (ReadCurInstrByte(3) & 0x0f) | (new_slot << 4));
    ShowMessage(TxtClonedSynth);
}
