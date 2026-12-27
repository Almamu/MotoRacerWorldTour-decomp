/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * port p's buttons, if its controller's type is one the modes taken allow
 * (the game's func_800B01A0), and both ports' together. Not Sony's code; GCC
 * 2.8.1, as the Makefile says. */

#include "input.h"

extern int D_801BFE4C; /* the modes taken */
extern unsigned short D_801CE6F8;

PadBuf *func_8013EC5C(int p);

/* Port p's buttons (a pressed one's bit set), or 0; with digital set, only a
 * digital controller's. */
unsigned short *func_8013ECC8(int port, int digital) {
    PadBuf *p;
    int type;
    int flags;
    int ok;
    int hi;
    int lo;

    p = func_8013EC5C(port);
    if (p == 0) {
        return 0;
    }
    type = p->type >> 4;
    flags = D_801BFE4C;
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
    D_801CE6F8 = ~(hi | lo);
    return &D_801CE6F8;
}

/* Both ports' buttons: port 1's in the high half, port 0's in the low. */
int func_8013ED84(void) {
    unsigned short *p;
    int bits;

    p = func_8013ECC8(1, 0);
    bits = 0;
    if (p != 0) {
        bits = *p;
    }
    bits <<= 16;
    p = func_8013ECC8(0, 0);
    if (p != 0) {
        bits |= *p;
    }
    return bits;
}
