extern char wStrBuffer[];
extern char *strcpy(char *destination, const char *source) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawMessageBar(void) nonbanked;

void ShowMessage(const char *message) nonbanked {
    const char *text = message;
    strcpy(wStrBuffer, text);
    FarCall(1, (unsigned int)DrawMessageBar);
}
