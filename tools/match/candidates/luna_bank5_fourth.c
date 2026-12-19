extern unsigned char MapMoveDir;
extern volatile sfr unsigned char SCX;
extern volatile sfr unsigned char SCY;

void MapStartTransition(unsigned char direction) nonbanked {
    MapMoveDir = direction;
    SCX = 0;
    SCY = 0;
}
