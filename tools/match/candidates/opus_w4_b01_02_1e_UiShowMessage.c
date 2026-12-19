extern unsigned char wMsgTimer;
extern unsigned int wMsgStrPtr;

unsigned char UiShowMessage(void) nonbanked {
    return wMsgTimer || wMsgStrPtr;
}
