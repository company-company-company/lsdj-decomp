/* Bank 06 sync-status words drawn in the top-right status cell. */

extern unsigned char wSyncMode, wPlayMode;
extern unsigned char wSyncHandshake, wSyncRun;
extern char TxtWait[], TxtLead[], TxtSync3[], TxtBlank4a[];
extern char TxtSync[], TxtWait2[], TxtBlank4b[];
extern char TxtSync2[], TxtBlank4c[], TxtLead2[], TxtBlank4d[];

extern void DrawStringAtCursor(char *text) nonbanked;
extern unsigned char ChainSyncStatusFlag(void) nonbanked;

void ChainDrawSyncStatus(void) nonbanked {
    if (wSyncHandshake)
        DrawStringAtCursor(TxtWait);
    else if (wSyncRun)
        DrawStringAtCursor(TxtLead);
    else if (ChainSyncStatusFlag())
        DrawStringAtCursor(TxtSync3);
    else
        DrawStringAtCursor(TxtBlank4a);
}

void ChainDrawLeadStatus(void) nonbanked {
    if (ChainSyncStatusFlag())
        DrawStringAtCursor(TxtSync);
    else if (wPlayMode)
        DrawStringAtCursor(TxtWait2);
    else
        DrawStringAtCursor(TxtBlank4b);
}

