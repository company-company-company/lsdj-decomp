/* Bank 1C $47B1: format the file space: clear names, free every block, stamp 'jk'. */
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;
extern void LoadFileListState(void) nonbanked;

void FormatFileSpace(void) nonbanked {
    unsigned char *p;
    WriteSongByte(4, (unsigned char *)0xbe78, 0);
    for (p = (unsigned char *)0xa000; (unsigned long)p != 0xa100; p++)
        WriteSongByte(4, p, 0);
    for (p = (unsigned char *)0xa140; (unsigned long)p != 0xa200; p++)
        WriteSongByte(4, p, 0xff);
    LoadFileListState();
    WriteSongByte(4, (unsigned char *)0xa13e, 'j');
    WriteSongByte(4, (unsigned char *)0xa13f, 'k');
}
