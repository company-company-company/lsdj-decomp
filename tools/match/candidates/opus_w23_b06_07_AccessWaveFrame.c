/* Bank 06 wave_frames nibble writer. */

extern unsigned char wSynth;

extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void CopySynthParam(void) nonbanked;

/* Store `value` (stored inverted) into the wave_frames nibble after
 * `position`, flagging the synth as edited first. */
void AccessWaveFrame(unsigned char position, unsigned char value) nonbanked {
    unsigned char *frame;
    unsigned char byte;

    if (position >= 0x20)
        DebugTrap();
    frame = (unsigned char *)0xa000 + ((unsigned int)wSynth << 4);
    CopySynthParam();
    value ^= 0x0f;
    position = (position + 1) & 0x1f;
    frame += position >> 1;
    byte = ReadSongByte(3, (unsigned int)frame);
    if (position & 1) {
        byte &= 0xf0;
        value = (value & 0x0f) | byte;
    } else {
        byte &= 0x0f;
        value <<= 4;
        value |= byte;
    }
    WriteSongByte(3, (unsigned int)frame, value);
}
