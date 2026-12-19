extern unsigned char EmptyNote[];
extern void DrawString(unsigned char *text) nonbanked;

void DrawEmptyNote(void) nonbanked {
    DrawString(EmptyNote);
}
