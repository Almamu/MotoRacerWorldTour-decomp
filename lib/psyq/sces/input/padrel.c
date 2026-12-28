/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the digital buttons all released to a handler (the game's InputDigitalRelease).
 * Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "pad2.h"

extern int gInputButtonBits[];         /* each button's bit */
extern unsigned short gInputDigital[]; /* each port's digital buttons */

void InputDigitalRelease(int port, H *h, int arg) {
    Ev ev;
    unsigned int i;
    Cb *tbl;

    i = 0;
    port &= 0xF;
    tbl = h->dig;
    ev.cur = 0;
    ev.pressed = 0;
    ev.released = gInputDigital[port];
    ev.old = gInputDigital[port];
    do {
        if (tbl[i] != 0 && (gInputDigital[port] & gInputButtonBits[i])) {
            ev.val = 0;
            gInputDigital[port] &= ~gInputButtonBits[i];
            tbl[i](&ev, arg, h->id);
        }
        i++;
    } while (i < 15);
}
