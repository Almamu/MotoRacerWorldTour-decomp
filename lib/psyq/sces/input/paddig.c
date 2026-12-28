/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * port p's buttons, if its controller's type is one the modes taken allow
 * (the game's InputButtons), and both ports' together. Not Sony's code; GCC
 * 2.8.1, as the Makefile says. */

#include "input.h"

extern int gInputModes; /* the modes taken */
extern unsigned short gInputButtonsRead;

PadBuf *InputPortBuf(int p);

/* Port p's buttons (a pressed one's bit set), or 0; with digital set, only a
 * digital controller's. */
unsigned short *InputButtons(int port, int digital) {
    PadBuf *p;
    int type;
    int flags;
    int ok;
    int hi;
    int lo;

    p = InputPortBuf(port);
    if (p == 0) {
        return 0;
    }
    type = p->type >> 4;
    flags = gInputModes;
    if (digital) {
        if (type == 4) {
            ok = flags & 4;
        } else {
            return 0;
        }
    } else if (type == 4 && (ok = flags & 4)) {
    } else if (type == 5 && (ok = flags & 8)) {
    } else if (type != 7) {
        return 0;
    } else {
        ok = flags & 0x10;
    }
    if (!ok) {
        return 0;
    }
    hi = p->data[1] << 8;
    lo = p->data[0];
    gInputButtonsRead = ~(hi | lo);
    return &gInputButtonsRead;
}

/* Both ports' buttons: port 1's in the high half, port 0's in the low. */
int InputBothButtons(void) {
    unsigned short *p;
    int bits;

    p = InputButtons(1, 0);
    bits = 0;
    if (p != 0) {
        bits = *p;
    }
    bits <<= 16;
    p = InputButtons(0, 0);
    if (p != 0) {
        bits |= *p;
    }
    return bits;
}
