/* Bank-0 ComparePtrBytes: put the smaller byte in the left cell. */

void ComparePtrBytes(unsigned char *left, unsigned char *right) nonbanked {
    unsigned char leftValue;
    unsigned char rightValue;
    unsigned char *leftPtr = left;

    leftValue = *leftPtr;
    rightValue = *right;

    if (rightValue < leftValue) {
        *leftPtr = rightValue;
        *right = leftValue;
    }
}
