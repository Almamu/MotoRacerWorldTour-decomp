/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the digital buttons all released to a handler (the game's InputDigitalRelease).
 * Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "pad2.h"

extern int D_801BFDAC[];            /* each button's bit */
extern unsigned short D_801BFE40[]; /* each port's digital buttons */

void InputDigitalRelease(int port, H *h, int arg) {
    Ev ev;
    unsigned int i;
    Cb *tbl;

    i = 0;
    port &= 0xF;
    tbl = h->dig;
    ev.cur = 0;
    ev.pressed = 0;
    ev.released = D_801BFE40[port];
    ev.old = D_801BFE40[port];
    do {
        if (tbl[i] != 0 && (D_801BFE40[port] & D_801BFDAC[i])) {
            ev.val = 0;
            D_801BFE40[port] &= ~D_801BFDAC[i];
            tbl[i](&ev, arg, h->id);
        }
        i++;
    } while (i < 15);
}
