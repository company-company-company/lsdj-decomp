/* Bank 06 sync-mode dispatcher for the status cell. */

extern unsigned char wSyncMode, wPlayMode;
extern char TxtSync2[], TxtBlank4c[], TxtLead2[], TxtBlank4d[];

extern void DrawStringAtCursor(char *text) nonbanked;
extern void ChainDrawSyncStatus(void) nonbanked;
extern void ChainDrawLeadStatus(void) nonbanked;

/* Case 7 falls through into the shared epilogue; its call block is the
 * ChainDrawStatusWord label in the disassembly. */
void DrawSyncStatus(void) nonbanked {
    switch (wSyncMode) {
    case 1:
        ChainDrawSyncStatus();
        break;
    case 3:
        ChainDrawLeadStatus();
        break;
    case 6:
        DrawStringAtCursor(wPlayMode ? TxtSync2 : TxtBlank4c);
        break;
    case 7:
        DrawStringAtCursor(wPlayMode ? TxtLead2 : TxtBlank4d);
        break;
    }
}
