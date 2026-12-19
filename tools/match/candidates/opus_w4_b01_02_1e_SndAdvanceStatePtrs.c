extern unsigned char wPtrPhraseRow, wPtrChainRow, wPtrNoteCountdown;
extern unsigned char wPtrGroove, wPtrGrooveRow, wPtrPhrase, wPtrNoteSrc;

void SndAdvanceStatePtrs(void) nonbanked {
    ++wPtrPhraseRow;
    ++wPtrChainRow;
    ++wPtrNoteCountdown;
    ++wPtrGroove;
    ++wPtrGrooveRow;
    ++wPtrPhrase;
    ++wPtrNoteSrc;
}
