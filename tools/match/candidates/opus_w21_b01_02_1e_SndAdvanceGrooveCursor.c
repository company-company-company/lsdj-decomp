extern volatile unsigned char rRAMB;
extern volatile sfr unsigned char hSoundCh;
extern unsigned char wKbdNoteQueued, wKbdEnabled[], wKbdNoteInjected, wKbdInstrument;
extern unsigned char *wPtrNoteSrc, *wPtrNoteCountdown;
extern unsigned char wChanDelayTicks[], wChanInstrument[], wSndUpdateFlags, wKitNoteNibbleMask;
extern void SndReadCursorByte(void) nonbanked;
extern void SndAdvanceGroove(void) nonbanked;
extern void SndLoadInstrument(unsigned char instrument) nonbanked;
extern void SndLoadChannelInstr(void) nonbanked;
extern void SndTransposeNote(void) nonbanked;

void SndAdvanceGrooveCursor(void) nonbanked {
    unsigned char delay;
    rRAMB = 0;

    if (wKbdNoteQueued && wKbdEnabled[hSoundCh]) {
        *wPtrNoteSrc = wKbdNoteQueued;
        wKbdNoteInjected = 1;
    } else {
        SndReadCursorByte();
    }
    SndAdvanceGroove();

    /* Leave at least one tick before the next note. */
    if (wChanDelayTicks[hSoundCh]) {
        if (*wPtrNoteCountdown > wChanDelayTicks[hSoundCh])
            delay = wChanDelayTicks[hSoundCh];
        else
            delay = *wPtrNoteCountdown - 1;
        wChanDelayTicks[hSoundCh] -= delay;
        *wPtrNoteCountdown = *wPtrNoteCountdown - delay;
    }

    if (wKbdNoteQueued && wKbdEnabled[hSoundCh]) {
        SndLoadInstrument(wKbdInstrument);
        wChanInstrument[hSoundCh] = wKbdInstrument;
    } else {
        SndLoadChannelInstr();
    }

    if (hSoundCh == 2 && wSndUpdateFlags)
        *wPtrNoteSrc &= wKitNoteNibbleMask;
    else
        SndTransposeNote();
}
