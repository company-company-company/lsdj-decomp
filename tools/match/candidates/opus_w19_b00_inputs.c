extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;
#define SELECT_BANK(n) do { hCurrentBank = (n); romBank = (n); } while (0)

extern unsigned char wKbdActionCh;
extern unsigned char wKbdQueueHead;
extern unsigned char wKbdHeldNote;
extern unsigned char wSelHoldFrames;
extern unsigned char wButtons;
extern unsigned char wChainScopeDirty;
extern unsigned char wChain;
extern unsigned char wChainRow;
extern unsigned char wSongCol;
extern unsigned char wSongScopeDirty;
extern unsigned char wSongRow;
extern unsigned char wInstrRemapDirty;
extern unsigned char wTransposeDirty;
extern unsigned char wSongTranspose;
extern unsigned char wSongTransposeDisp;
extern unsigned char wLiveStartCol;
extern unsigned char wLiveMode;
extern unsigned char wSavedLiveMode;
extern unsigned char wCursorButtonHold;
extern unsigned char wPhrase;
extern unsigned char wGrooveCacheValid;
extern unsigned char wButtonsSame;
extern unsigned char wKeyDelayTimer;
extern unsigned char wKeyDelay;
extern unsigned char wKeyRepeatTimer;
extern unsigned char wKeyRepeat;
extern unsigned char wAPressEnabled;
extern unsigned char wSelectHeld;
extern unsigned char wBHeld;
extern unsigned char wColPhrase[];
extern unsigned char wColChain[];
extern unsigned char wUnusedC44B[];
extern unsigned char wPendingCommands[];
extern unsigned int wTableCellAPtr;
extern unsigned int wTableCellBPtr;
extern unsigned char *wTopBarMarkPtr;
extern unsigned char ProcessLinkQueue(void) nonbanked;
extern unsigned char GetNextButtons(void) nonbanked;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern void MarkPhraseUsed(unsigned char phrase) nonbanked;
extern unsigned char ReadSeqByte(unsigned char column, unsigned char row) nonbanked;
extern void UiValidateByte(unsigned char value) nonbanked;
extern void InitRemapTable(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int addr, unsigned char value) nonbanked;
extern void StopPlayback(void) nonbanked;
extern void SyncApplyMode(void) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void WritePhraseNoteRaw(unsigned char phrase, unsigned char row, unsigned char value) nonbanked;
extern void WriteTableCmd1(unsigned char row, unsigned char value) nonbanked;
extern void GrooveResetState(void) nonbanked;
extern unsigned char HandleButtonEvent(void) nonbanked;

unsigned char ProcessInput(void) nonbanked {
    unsigned char buttons, value, row, command, handled;

    wKbdActionCh = 0xff;
    if (wKbdQueueHead) {
        SELECT_BANK(7);
        do {
            buttons = ProcessLinkQueue();
        } while (--wKbdQueueHead && buttons == 0xff);
        if (buttons == 0xff)
            return 1;
    } else {
        buttons = GetNextButtons();
        if (wKbdHeldNote) {
            if (buttons)
                wKbdHeldNote = 0;
            else
                return 1;
        }
    }
    if (buttons) {
        if (buttons != 0x40)
            wSelHoldFrames = 0;
        else if (!wButtons)
            wSelHoldFrames = 1;
    } else if (wSelHoldFrames) {
        buttons = 0x43;
        wSelHoldFrames = 0;
    }

    if ((wButtons & 0x10) && !(buttons & 0x10)) {
        if (wChainScopeDirty) {
            wChainScopeDirty = 0;
            SELECT_BANK(2);
            {
                unsigned char chainRow = wChainRow;
                value = SndGetChainPhrase(wChain, chainRow);
            }
            if (value != 0xff) {
                SELECT_BANK(1);
                MarkPhraseUsed(value);
                wColPhrase[wSongCol] = value;
            }
        }
        if (wSongScopeDirty) {
            wSongScopeDirty = 0;
            SELECT_BANK(2);
            value = ReadSeqByte(wSongCol, wSongRow);
            if (value < 0x80) {
                SELECT_BANK(1);
                UiValidateByte(value);
                wColChain[wSongCol] = value;
            }
        }
        if (wInstrRemapDirty) {
            SELECT_BANK(0x1f);
            InitRemapTable();
        }
        if (wTransposeDirty) {
            wTransposeDirty = 0;
            wSongTranspose = wSongTransposeDisp;
            WriteSongByte(1, 0xbfb5, wSongTranspose);
        }
        if (wLiveStartCol != 0xff) {
            wLiveStartCol = 0xff;
            SELECT_BANK(2);
            StopPlayback();
            wLiveMode = wSavedLiveMode;
            SyncApplyMode();
            return 0;
        }
        if (wCursorButtonHold != 0xff) {
            for (row = 0; row < 16; row++) {
                command = wPendingCommands[row];
                if (command) {
                    if (command > 0x13)
                        DebugTrap();
                    switch (wCursorButtonHold) {
                    case 0:
                        SELECT_BANK(4);
                        WritePhraseNoteRaw(wPhrase, row, command);
                        break;
                    case 1:
                        SELECT_BANK(5);
                        wTableCellAPtr = 0xb680;
                        wTableCellBPtr = 0xb880;
                        WriteTableCmd1(row, command);
                        break;
                    case 2:
                        SELECT_BANK(5);
                        wTableCellAPtr = 0xba80;
                        wTableCellBPtr = 0xbc80;
                        WriteTableCmd1(row, command);
                        break;
                    }
                    wUnusedC44B[wSongCol] = command;
                    wPendingCommands[row] = 0;
                }
            }
            wCursorButtonHold = 0xff;
        }
        if (wGrooveCacheValid) {
            SELECT_BANK(0x1d);
            GrooveResetState();
        }
    }

    if (buttons) {
        handled = 1;
        if (*wTopBarMarkPtr != '!' && (buttons & 0x10) && (buttons & 0x6f)) {
            *wTopBarMarkPtr = '!';
            WriteSongByte(1, 0xbfc1, '!');
        }
        wButtonsSame = wButtons == buttons;
        if (wButtonsSame == 0) {
            wKeyDelayTimer = wKeyDelay;
            wKeyRepeatTimer = wKeyRepeat;
        }
        wButtons = buttons;
        if (wKeyDelay == wKeyDelayTimer) {
            SELECT_BANK(3);
            if ((handled = HandleButtonEvent()))
                wKeyDelayTimer--;
        } else if (wKeyDelayTimer) {
            wKeyDelayTimer--;
        } else {
            if (wKeyRepeatTimer == wKeyRepeat) {
                SELECT_BANK(3);
                if (!(handled = HandleButtonEvent())) {
                    wKeyRepeatTimer = wKeyRepeat;
                    wKeyDelayTimer = wKeyDelay;
                }
            }
            if (wKeyRepeatTimer)
                wKeyRepeatTimer--;
            else
                wKeyRepeatTimer = wKeyRepeat;
        }
        if (handled && (wButtons & 0xf0))
            wAPressEnabled = 0;
        return !handled;
    }
    if (wButtons) {
        wButtons = 0;
        wSelectHeld = 0;
        wAPressEnabled = 1;
        wBHeld = 0;
        wKeyDelayTimer = wKeyDelay;
        wKeyRepeatTimer = wKeyRepeat;
    }
    return 1;
}
