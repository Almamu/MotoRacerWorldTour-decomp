/* The game's pad layer (its second object, lib/psyq/langimg/input/): the digital buttons all released to a handler.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

void func_800AF608(int port, H *h, int arg) {
    Ev ev;
    unsigned int i;
    unsigned short old;

    i = 0;
    port &= 0xF;
    old = D_800C3C68[port];
    ev.cur = 0;
    ev.pressed = 0;
    ev.released = old;
    ev.old = old;
    do {
        if (h->dig[i] != 0 && (D_800C3C68[port] & D_800C3BC4[i])) {
            ev.val = 0;
            D_800C3C68[port] &= ~D_800C3BC4[i];
            h->dig[i](&ev, arg, h->id);
        }
        i++;
    } while (i < 15);
}
