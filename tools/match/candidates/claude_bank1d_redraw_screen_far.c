/* Bank $1D: RedrawScreenFar. */
extern void FarCall(unsigned char bank, unsigned int function) nonbanked;
extern void RedrawScreen(void) nonbanked;

void RedrawScreenFar(void) nonbanked {
    FarCall(1, (unsigned int)RedrawScreen);
}
