extern unsigned int wVramCursor;
extern void DrawString(char *text) nonbanked;
extern void DrawFormat(char *format, ...) nonbanked;
extern void DrawFreedTables(void) nonbanked;
extern unsigned char MarkInstrUsed(void) nonbanked;
extern unsigned char BuildUsedTablesMap(void) nonbanked;
extern unsigned char TableIsReferenced(void) nonbanked;

void CleanInstrData(void) nonbanked {
    wVramCursor = 0x98a4;
    DrawString("DE-DUPE...");
    DrawFreedTables();
    wVramCursor = 0x98c4;
    DrawString("FREEING:");
    wVramCursor = 0x98e4;
    DrawFormat("INSTRS....");
    DrawFormat("%d", (unsigned int)MarkInstrUsed());
    wVramCursor = 0x9904;
    DrawFormat("TABLES....");
    DrawFormat("%d", (unsigned int)BuildUsedTablesMap());
    wVramCursor = 0x9924;
    DrawFormat("SYNTHS....");
    DrawFormat("%d", (unsigned int)TableIsReferenced());
    wVramCursor = 0x9964;
    DrawFormat("OK!");
}
