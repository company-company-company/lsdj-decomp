extern unsigned char FxMnemonics[];
extern void DrawStringIndexed(unsigned char character) nonbanked;

void DrawCmdLetter(unsigned char command) nonbanked {
    DrawStringIndexed(!(command > 0x13) ? FxMnemonics[command] : 0x3f);
}
