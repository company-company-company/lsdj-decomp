/* Reset playback cursors, command pointers, editor fields, and remap sentinels.
 * Recovered from bank 0 $3a25-$3d7b; fixed memory names follow the RAM map.
 * Individual stores preserve the original reset order and generated code.
 * Requires --nogcse: SDCC 2.2.1's global CSE crashes on the named-pointer
 * assignments. The manifest supplies that flag and constant-store folding. */
#define wChanModFlag (*(unsigned char *)0xc0a0)
#define wChanModFlagPu2 (*(unsigned char *)0xc0a1)
#define wChanModFlagWav (*(unsigned char *)0xc0a2)
#define wChanModFlagNoi (*(unsigned char *)0xc0a3)
#define wPhraseCmdPtr (*(unsigned int *)0xc110)
#define wPhraseCmdPtrPu2 (*(unsigned int *)0xc112)
#define wPhraseCmdPtrWav (*(unsigned int *)0xc114)
#define wPhraseCmdPtrNoi (*(unsigned int *)0xc116)
#define wTableCmd1Ptr (*(unsigned int *)0xc118)
#define wTableCmd1PtrPu2 (*(unsigned int *)0xc11a)
#define wTableCmd1PtrWav (*(unsigned int *)0xc11c)
#define wTableCmd1PtrNoi (*(unsigned int *)0xc11e)
#define wTableCmd2Ptr (*(unsigned int *)0xc120)
#define wTableCmd2PtrPu2 (*(unsigned int *)0xc122)
#define wTableCmd2PtrWav (*(unsigned int *)0xc124)
#define wTableCmd2PtrNoi (*(unsigned int *)0xc126)
#define wChanGroove (*(unsigned char *)0xc150)
#define wChanGroovePu2 (*(unsigned char *)0xc151)
#define wChanGrooveWav (*(unsigned char *)0xc152)
#define wChanGrooveNoi (*(unsigned char *)0xc153)
#define wChanTablePlayed (*(unsigned char *)0xc154)
#define wChanTablePlayedPu2 (*(unsigned char *)0xc155)
#define wChanTablePlayedWav (*(unsigned char *)0xc156)
#define wChanTablePlayedNoi (*(unsigned char *)0xc157)
#define wChanGrooveRow (*(unsigned char *)0xc158)
#define wChanGrooveRowPu1Hi (*(unsigned char *)0xc159)
#define wChanGrooveRowPu2 (*(unsigned char *)0xc15a)
#define wChanGrooveRowPu2Hi (*(unsigned char *)0xc15b)
#define wChanPhraseRow (*(unsigned char *)0xc16c)
#define wChanPhraseRowPu2 (*(unsigned char *)0xc16d)
#define wChanPhraseRowWav (*(unsigned char *)0xc16e)
#define wChanPhraseRowNoi (*(unsigned char *)0xc16f)
#define wChanChainRow (*(unsigned char *)0xc17c)
#define wChanChainRow_1 (*(unsigned char *)0xc17d)
#define wChanChainRow_2 (*(unsigned char *)0xc17e)
#define wChanChainRow_3 (*(unsigned char *)0xc17f)
#define wChanSongRow (*(unsigned char *)0xc200)
#define wChanSongRowPu2 (*(unsigned char *)0xc201)
#define wChanSongRowWav (*(unsigned char *)0xc202)
#define wChanSongRowNoi (*(unsigned char *)0xc203)
#define wChanTable (*(unsigned char *)0xc204)
#define wChanTablePu2 (*(unsigned char *)0xc205)
#define wChanTableWav (*(unsigned char *)0xc206)
#define wChanTableNoi (*(unsigned char *)0xc207)
#define wChanTableRow1 (*(unsigned char *)0xc208)
#define wChanTableRow1Pu2 (*(unsigned char *)0xc209)
#define wChanTableRow1Wav (*(unsigned char *)0xc20a)
#define wChanTableRow1Noi (*(unsigned char *)0xc20b)
#define wChanTableRow2 (*(unsigned char *)0xc20c)
#define wChanTableRow2Pu2 (*(unsigned char *)0xc20d)
#define wChanTableRow2Wav (*(unsigned char *)0xc20e)
#define wChanTableRow2Noi (*(unsigned char *)0xc20f)
#define wChanInstr (*(unsigned char *)0xc210)
#define wChanInstrPu1Hi (*(unsigned char *)0xc211)
#define wChanInstrPu2 (*(unsigned char *)0xc212)
#define wChanInstrPu2Hi (*(unsigned char *)0xc213)
#define wChanNextSongRow (*(unsigned char *)0xc2fc)
#define wChanNextSongRowPu1Hi (*(unsigned char *)0xc2fd)
#define wChanNextSongRowPu2 (*(unsigned char *)0xc2fe)
#define wChanNextSongRowPu2Hi (*(unsigned char *)0xc2ff)
#define wChanDispNote (*(unsigned char *)0xc41f)
#define wChanDispNote_1 (*(unsigned char *)0xc420)
#define wChanDispNoteWav (*(unsigned char *)0xc421)
#define wChanDispNoteNoi (*(unsigned char *)0xc422)
#define wUnusedC44B (*(unsigned char *)0xc44b)
#define wUnusedC44C (*(unsigned char *)0xc44c)
#define wUnusedC44D (*(unsigned char *)0xc44d)
#define wUnusedC44E (*(unsigned char *)0xc44e)
#define wColChain (*(unsigned char *)0xc44f)
#define wColChainPu2 (*(unsigned char *)0xc450)
#define wColChainWav (*(unsigned char *)0xc451)
#define wColChainNoi (*(unsigned char *)0xc452)
#define wColPhrase (*(unsigned char *)0xc453)
#define wColPhrasePu2 (*(unsigned char *)0xc454)
#define wColPhraseWav (*(unsigned char *)0xc455)
#define wColPhraseNoi (*(unsigned char *)0xc456)
#define wDefaultNotes_p3 (*(unsigned char *)0xc907)
#define wDefaultNotes_p4 (*(unsigned char *)0xc908)
#define wDefaultNotes_p5 (*(unsigned char *)0xc909)
#define wPhraseInstrCache (*(unsigned char *)0xc90a)
#define wWordClipCell0 (*(unsigned char *)0xc935)
#define wWordClipCell1 (*(unsigned char *)0xc936)
#define wInstrRemapTable (*(unsigned char *)0xc9b8)
#define wInstrRemapTable_1 (*(unsigned char *)0xc9b9)
#define wInstrRemapTable_2 (*(unsigned char *)0xc9ba)
#define wInstrRemapTable_3 (*(unsigned char *)0xc9bb)
#define wInstrRemapTable_4 (*(unsigned char *)0xc9bc)
#define wInstrRemapTable_5 (*(unsigned char *)0xc9bd)
#define wInstrRemapTable_6 (*(unsigned char *)0xc9be)
#define wInstrRemapTable_7 (*(unsigned char *)0xc9bf)
#define wInstrRemapTable_8 (*(unsigned char *)0xc9c0)
#define wInstrRemapTable_9 (*(unsigned char *)0xc9c1)
#define wInstrRemapTable_10 (*(unsigned char *)0xc9c2)
#define wInstrRemapTable_11 (*(unsigned char *)0xc9c3)
#define wInstrRemapTable_12 (*(unsigned char *)0xc9c4)
#define wInstrRemapTable_13 (*(unsigned char *)0xc9c5)
#define wInstrRemapTable_14 (*(unsigned char *)0xc9c6)
#define wInstrRemapTable_15 (*(unsigned char *)0xc9c7)

extern unsigned char wCurrentScreen;
extern unsigned char wChainScopeDirty;
extern unsigned char wSongScopeDirty;
extern unsigned char wAPressEnabled;
extern unsigned char wCursorMode;
extern unsigned char wPhrase;
extern unsigned char wPhraseCol;
extern unsigned char wGroove;
extern unsigned char wChain;
extern unsigned char wChainCol;
extern unsigned char wChainRow;
extern unsigned char wTable;
extern unsigned char wSongScroll;
extern unsigned char wSongCol;
extern unsigned char wSongRow;
extern unsigned char wInstrField;
extern unsigned char wInstrCursorCol;
extern unsigned char wSpeechCursorRow;
extern unsigned char wSynth;
extern unsigned char wWaveCursor;
extern unsigned char wKbdCursorCol;
extern unsigned char wKbdCursorRow;
extern unsigned char wSynthScreen;
extern unsigned char wSynthCursor;
extern unsigned char wSynthCursor_p1;
extern unsigned char wCursorButtonHold;
extern unsigned char wColInstrument_p4;
extern unsigned char wWavPlayMode;
extern unsigned char wColorSet_p1;
extern unsigned char * wStringSrc;
extern unsigned char StringBase[];
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned char wSelectDigitPal;
extern unsigned char wSelectPal;
extern unsigned char wLiveStartCol;
extern void *wPtrChainRow;
extern void *wPtrPhraseRow;
extern void *wPtrNoteCountdown;
extern void *wPtrGroove;
extern void *wPtrGrooveRow;
extern void *wPtrPhrase;
extern void *wPtrNoteSrc;
extern void *wPtrStepCountdown;
extern void *wPtrTableStep;
extern unsigned char wMapCol;
extern unsigned char wMapRow;
extern unsigned char wMapProjectCol;
extern unsigned char wMapSynthCol;
extern unsigned char wDefaultNotes;
extern unsigned char wTableCol;
extern unsigned char wTableRow;
extern unsigned char wTableEnvCache;
extern unsigned char wTableTransCache;
extern unsigned char wHelpOpenEntry;
extern unsigned char wHelpCursorRow;
extern unsigned char wWordEditRow;
extern unsigned char wWordEditCol;
extern unsigned char wChainCellValue;
extern unsigned char wSramFsFlag;
extern unsigned char wGrooveRow;
extern unsigned char wAnalogOutTimer;
extern unsigned char wSyncTick;
extern unsigned char wSyncRxPos;
extern unsigned char wKbdQueueTail;
extern unsigned char wKbdTranspose;

extern unsigned char ChanChainRows;
extern unsigned char ChanPhraseRows;
extern unsigned char ChanNoteCountdowns;
extern unsigned char ChanGrooves;
extern unsigned char ChanGrooveRows;
extern unsigned char ChanPhrases;
extern unsigned char ChanNotes;
extern unsigned char ChanStepCountdowns;
extern unsigned char ChanTableSteps;

void ResetWorkState(void) nonbanked {
    wChanModFlag = 0x0000;
    wChanModFlagPu2 = 0x0000;
    wChanModFlagWav = 0x0000;
    wChanModFlagNoi = 0x0000;
    wPhraseCmdPtr = 0x0140;
    wPhraseCmdPtrPu2 = 0x0140;
    wPhraseCmdPtrWav = 0x0140;
    wPhraseCmdPtrNoi = 0x0140;
    wTableCmd1Ptr = 0x0140;
    wTableCmd1PtrPu2 = 0x0140;
    wTableCmd1PtrWav = 0x0140;
    wTableCmd1PtrNoi = 0x0140;
    wTableCmd2Ptr = 0x0140;
    wTableCmd2PtrPu2 = 0x0140;
    wTableCmd2PtrWav = 0x0140;
    wTableCmd2PtrNoi = 0x0140;
    wChanGroove = 0x0000;
    wChanGroovePu2 = 0x0000;
    wChanGrooveWav = 0x0000;
    wChanGrooveNoi = 0x0000;
    wChanTablePlayed = 0x0000;
    wChanTablePlayedPu2 = 0x0000;
    wChanTablePlayedWav = 0x0000;
    wChanTablePlayedNoi = 0x0000;
    wChanGrooveRow = 0x00ff;
    wChanGrooveRowPu1Hi = 0x00ff;
    wChanGrooveRowPu2 = 0x00ff;
    wChanGrooveRowPu2Hi = 0x00ff;
    wChanPhraseRow = 0x00ff;
    wChanPhraseRowPu2 = 0x00ff;
    wChanPhraseRowWav = 0x00ff;
    wChanPhraseRowNoi = 0x00ff;
    wChanChainRow = 0x00ff;
    wChanChainRow_1 = 0x00ff;
    wChanChainRow_2 = 0x00ff;
    wChanChainRow_3 = 0x00ff;
    wChanSongRow = 0x00ff;
    wChanSongRowPu2 = 0x00ff;
    wChanSongRowWav = 0x00ff;
    wChanSongRowNoi = 0x00ff;
    wChanTable = 0x00ff;
    wChanTablePu2 = 0x00ff;
    wChanTableWav = 0x00ff;
    wChanTableNoi = 0x00ff;
    wChanTableRow1 = 0x00ff;
    wChanTableRow1Pu2 = 0x00ff;
    wChanTableRow1Wav = 0x00ff;
    wChanTableRow1Noi = 0x00ff;
    wChanTableRow2 = 0x00ff;
    wChanTableRow2Pu2 = 0x00ff;
    wChanTableRow2Wav = 0x00ff;
    wChanTableRow2Noi = 0x00ff;
    wChanInstr = 0x00ff;
    wChanInstrPu1Hi = 0x00ff;
    wChanInstrPu2 = 0x00ff;
    wChanInstrPu2Hi = 0x00ff;
    wChanNextSongRow = 0x00ff;
    wChanNextSongRowPu1Hi = 0x00ff;
    wChanNextSongRowPu2 = 0x00ff;
    wChanNextSongRowPu2Hi = 0x00ff;
    wCurrentScreen = 0x0004;
    wChainScopeDirty = 0x0000;
    wSongScopeDirty = 0x0000;
    wAPressEnabled = 0x0001;
    wCursorMode = 0x0001;
    wPhrase = 0x0000;
    wPhraseCol = 0x0000;
    wGroove = 0x0000;
    wChain = 0x0000;
    wChainCol = 0x0000;
    wChainRow = 0x0000;
    wTable = 0x0000;
    wSongScroll = 0x0000;
    wSongCol = 0x0000;
    wSongRow = 0x0000;
    wChanDispNote = 0x0000;
    wChanDispNote_1 = 0x0000;
    wChanDispNoteWav = 0x0000;
    wChanDispNoteNoi = 0x0000;
    wInstrField = 0x0000;
    wInstrCursorCol = 0x0000;
    wSpeechCursorRow = 0x0000;
    wSynth = 0x0000;
    wWaveCursor = 0x0000;
    wKbdCursorCol = 0x0009;
    wKbdCursorRow = 0x0003;
    wSynthScreen = 0x0000;
    wSynthCursor = 0x0000;
    wSynthCursor_p1 = 0x0000;
    wUnusedC44B = 0x0001;
    wUnusedC44C = 0x0001;
    wUnusedC44D = 0x0001;
    wUnusedC44E = 0x0001;
    wColChain = 0x00ff;
    wColChainPu2 = 0x00ff;
    wColChainWav = 0x00ff;
    wColChainNoi = 0x00ff;
    wColPhrase = 0x00ff;
    wColPhrasePu2 = 0x00ff;
    wColPhraseWav = 0x00ff;
    wColPhraseNoi = 0x00ff;
    wCursorButtonHold = 0x00ff;
    wColInstrument_p4 = 0x0000;
    wWavPlayMode = 0x0000;
    wColorSet_p1 = 0x0001;
    wStringSrc = StringBase - 32;
    wShadowDigitPal = 0x0049;
    wShadowPal = 0x0046;
    wSelectDigitPal = 0x008e;
    wSelectPal = 0x008b;
    wLiveStartCol = 0x00ff;
    wPtrChainRow = &ChanChainRows;
    wPtrPhraseRow = &ChanPhraseRows;
    wPtrNoteCountdown = &ChanNoteCountdowns;
    wPtrGroove = &ChanGrooves;
    wPtrGrooveRow = &ChanGrooveRows;
    wPtrPhrase = &ChanPhrases;
    wPtrNoteSrc = &ChanNotes;
    wPtrStepCountdown = &ChanStepCountdowns;
    wPtrTableStep = &ChanTableSteps;
    wMapCol = 0x0000;
    wMapRow = 0x0001;
    wMapProjectCol = 0x0000;
    wMapSynthCol = 0x0002;
    wDefaultNotes = 0x0003;
    wDefaultNotes_p3 = 0x0001;
    wDefaultNotes_p4 = 0x0001;
    wDefaultNotes_p5 = 0x0001;
    wPhraseInstrCache = 0x0001;
    wTableCol = 0x0000;
    wTableRow = 0x0000;
    wTableEnvCache = 0x0000;
    wTableTransCache = 0x0000;
    wHelpOpenEntry = 0x0000;
    wHelpCursorRow = 0x0000;
    wWordClipCell0 = 0x0001;
    wWordClipCell1 = 0x0000;
    wWordEditRow = 0x0000;
    wWordEditCol = 0x0000;
    wChainCellValue = 0x0000;
    wSramFsFlag = 0x0000;
    wInstrRemapTable = 0x00ff;
    wInstrRemapTable_1 = 0x00ff;
    wInstrRemapTable_2 = 0x00ff;
    wInstrRemapTable_3 = 0x00ff;
    wInstrRemapTable_4 = 0x00ff;
    wInstrRemapTable_5 = 0x00ff;
    wInstrRemapTable_6 = 0x00ff;
    wInstrRemapTable_7 = 0x00ff;
    wInstrRemapTable_8 = 0x00ff;
    wInstrRemapTable_9 = 0x00ff;
    wInstrRemapTable_10 = 0x00ff;
    wInstrRemapTable_11 = 0x00ff;
    wInstrRemapTable_12 = 0x00ff;
    wInstrRemapTable_13 = 0x00ff;
    wInstrRemapTable_14 = 0x00ff;
    wInstrRemapTable_15 = 0x00ff;
    wGrooveRow = 0x0000;
    wAnalogOutTimer = 0x0003;
    wSyncTick = 0x00ff;
    wSyncRxPos = 0x00ff;
    wKbdQueueTail = 0x00ff;
    wKbdTranspose = 0x0009;
}
