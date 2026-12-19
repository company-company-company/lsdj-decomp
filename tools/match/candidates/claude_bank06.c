/* Bank 06 (chain / wave screens) helpers recovered as SDCC C. */

extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned char wWaveCursor;

extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawTopBar(void);
extern void MapDrawTopRow(void);
extern void LoadKitSampleInfo(unsigned char position) nonbanked;
extern unsigned char ChainReadPhraseNote(unsigned char position) nonbanked;
extern void AccessWaveFrame(unsigned char position, unsigned char value) nonbanked;
extern void ChainSetCursorSprite(void) nonbanked;
extern void ChainDrawWaveform(void) nonbanked;

void ChainDrawCursorByte(void) nonbanked {
    LoadKitSampleInfo(wWaveCursor >> 1);
}

void ChainDrawRow16(void) nonbanked {
    unsigned char i;
    for (i = 0; i < 16; i++)
        LoadKitSampleInfo(i);
}


extern void DebugTrap(void) nonbanked;

/* Synth parameter flag bytes: groups with bit 3 set live at $BFC4, the
 * rest at $BFC5. The byte mask keeps the bit test on the argument cell. */
unsigned int ChainCalcParamAddr(unsigned char parameter) nonbanked {
    unsigned long address;
    unsigned int result;

    if (parameter & (unsigned char)8)
        address = 0xbfc4;
    else
        address = 0xbfc5;
    result = (unsigned int)address;
    if (parameter >= 16)
        DebugTrap();
    return result;
}

extern unsigned char wSynth;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;

/* BG tilemap pointer for cell (x, y) in the $9800 map. */
unsigned char *ChainCalcSampleAddr(unsigned char x, unsigned char y) nonbanked {
    unsigned int offset;
    unsigned long address;

    offset = y;
    offset <<= 5;
    offset += x;
    address = offset;
    address |= 0x9800;
    offset = address;
    return (unsigned char *)offset;
}

/* Read the wave_frames nibble after `position` (SRAM bank 3 $A000; 16
 * bytes = 32 nibbles per synth, high nibble first), stored inverted. */
unsigned char ChainReadPhraseNote(unsigned char position) nonbanked {
    unsigned char *frame;
    unsigned char value;

    if (position >= 0x20)
        DebugTrap();
    position = (position + 1) & 0x1f;
    frame = (unsigned char *)0xa000 + ((unsigned int)wSynth << 4);
    frame += position >> 1;
    value = ReadSongByte(3, (unsigned int)frame);
    if (position & 1)
        value &= 0x0f;
    else
        value >>= 4;
    value ^= 0x0f;
    return value;
}
