extern const char TxtOutOfMemory[];
extern const char TxtTapAddChain[];
extern const char TxtTapAddPhrase[];
extern const char TxtMax16Marks[];
extern void ShowMessage(const char *text) nonbanked;

void ShowOutOfMemory(void) nonbanked {
    ShowMessage(TxtOutOfMemory);
}

void ShowTapAddChain(void) nonbanked {
    ShowMessage(TxtTapAddChain);
}

void ShowTapAddPhrase(void) nonbanked {
    ShowMessage(TxtTapAddPhrase);
}

void ShowMax16Marks(void) nonbanked {
    ShowMessage(TxtMax16Marks);
}
