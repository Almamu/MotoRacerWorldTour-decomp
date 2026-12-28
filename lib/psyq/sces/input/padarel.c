/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the analog buttons all released to a handler, and its axes told (the
 * game's InputAnalogRelease). Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "pad2.h"

extern int gInputButtonBits[];        /* each button's bit */
extern unsigned short gInputAnalog[]; /* each port's analog buttons */

void InputAnalogRelease(int port, H *h, int arg) {
    Ev ev;
    unsigned int i;
    Cb *tbl;

    i = 0;
    port &= 0xF;
    tbl = h->ana;
    ev.cur = 0;
    ev.pressed = 0;
    ev.released = gInputAnalog[port];
    ev.old = gInputAnalog[port];
    do {
        if (tbl[i] != 0 && (gInputAnalog[port] & gInputButtonBits[i])) {
            ev.val = 0;
            gInputAnalog[port] &= ~gInputButtonBits[i];
            tbl[i](&ev, arg, h->id);
        }
        i++;
    } while (i < 17);
    ev.val = 0;
    if (h->axis[0] != 0) {
        h->axis[0](&ev, arg, h->id);
    }
    if (h->axis[1] != 0) {
        h->axis[1](&ev, arg, h->id);
    }
    if (h->axis[2] != 0) {
        h->axis[2](&ev, arg, h->id);
    }
    if (h->axis[3] != 0) {
        h->axis[3](&ev, arg, h->id);
    }
}
