/* Bank 1C song-format upgrade steps that patch instruments by type. */
typedef void (*InstrCallback)(void) nonbanked;
extern void FileForEachInstrType(unsigned char type, InstrCallback callback) nonbanked;
extern void FileUpgradeV0Kit(void) nonbanked;
extern void FileUpgradeV1Kit(void) nonbanked;
extern void FileUpgradeV3Pulse(void) nonbanked;
extern void FileUpgradeV3Kit(void) nonbanked;
extern void FileUpgradeV5Wave(void) nonbanked;
extern void FileUpgradeV6Wave(void) nonbanked;

/* $61D6 */
void FileUpgradeV0(void) nonbanked {
    FileForEachInstrType(2, FileUpgradeV0Kit);
}

/* $621D */
void FileUpgradeV1(void) nonbanked {
    FileForEachInstrType(2, FileUpgradeV1Kit);
}

/* $630F */
void FileUpgradeV3(void) nonbanked {
    FileForEachInstrType(0, FileUpgradeV3Pulse);
    FileForEachInstrType(1, FileUpgradeV3Pulse);
    FileForEachInstrType(2, FileUpgradeV3Kit);
}

/* $63C6 */
void FileUpgradeV5(void) nonbanked {
    FileForEachInstrType(1, FileUpgradeV5Wave);
}

/* $640B */
void FileUpgradeV6(void) nonbanked {
    FileForEachInstrType(1, FileUpgradeV6Wave);
}


extern void FileUpgradeV8Wave(void) nonbanked;
extern void FileUpgradeV9Wave(void) nonbanked;
extern void FileUpgradeV10Pulse(void) nonbanked;

/* $6503 */
void FileUpgradeV8(void) nonbanked {
    FileForEachInstrType(1, FileUpgradeV8Wave);
}

/* $6530 */
void FileUpgradeV9(void) nonbanked {
    FileForEachInstrType(1, FileUpgradeV9Wave);
}

/* $656B */
void FileUpgradeV10(void) nonbanked {
    FileForEachInstrType(0, FileUpgradeV10Pulse);
    FileForEachInstrType(3, FileUpgradeV10Pulse);
}

extern void FileUpgradeV12Pulse(void) nonbanked;
extern void FileUpgradeV14Pulse(void) nonbanked;
extern void FileUpgradeV15Wave(void) nonbanked;
extern void FileUpgradeV17bPulse(void) nonbanked;

/* $6959 */
void FileUpgradeV12(void) nonbanked {
    FileForEachInstrType(0, FileUpgradeV12Pulse);
    FileForEachInstrType(3, FileUpgradeV12Pulse);
}

/* $6AD2 */
void FileUpgradeV14(void) nonbanked {
    FileForEachInstrType(0, FileUpgradeV14Pulse);
    FileForEachInstrType(3, FileUpgradeV14Pulse);
}

/* $6B08 */
void FileUpgradeV15(void) nonbanked {
    FileForEachInstrType(1, FileUpgradeV15Wave);
}

/* $6C46 */
void FileUpgradeV17b(void) nonbanked {
    FileForEachInstrType(0, FileUpgradeV17bPulse);
}
