extern const unsigned char SongHexDigits[];
extern unsigned char TableUsed[];
extern unsigned char FileNameBuffer[];
extern void DebugTrap(void) nonbanked;

unsigned char SongHexDigit(unsigned char index) nonbanked {
    return SongHexDigits[index];
}

unsigned char InstrHGetTableUsed(unsigned char index) nonbanked {
    return TableUsed[index];
}

unsigned char FileGetNameChar(unsigned char index) nonbanked {
    if (index >= 32) {
        DebugTrap();
    }
    return FileNameBuffer[index];
}

void InstrHMarkTableUsed(unsigned char index) nonbanked {
    if (index < 32) {
        TableUsed[index] = 1;
    }
}
