/* The game's pad layer (its second object, lib/psyq/langimg/input/): the digital buttons all released to a handler, and the analog buttons' presses and releases and the axes to its callbacks.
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

int func_800AF700(int port, H *h, int arg, int test) {
    Ev ev;
    int ret;
    unsigned int i;
    Cb *tbl;
    int old;
    Ana *a;

    ret = 0;
    old = D_800C3C6C[port];
    port &= 0xF;
    a = func_800AF110(port);
    ev.cur = a->buttons;
    ev.pressed = a->buttons & (a->buttons ^ old);
    ev.released = old & (a->buttons ^ old);
    ev.old = old;
    ev.port = port;
    if (a != 0) {
        if (!test) {
            tbl = h->ana;
            if (h->anaAny != 0) {
                h->anaAny(&ev, arg, h->id);
            }
        }
        for (i = 0; i < 17; i++) {
            if (!test) {
                if (tbl[i] != 0) {
                    if (a->buttons & D_800C3BC4[i]) {
                        if (old & D_800C3BC4[i]) {
                            ev.val = 0xFE;
                            tbl[i](&ev, arg, h->id);
                            ret = 1;
                            if (D_800C3BB8) {
                                goto end;
                            }
                        } else {
                            D_800C3C6C[port] |= D_800C3BC4[i];
                            ev.val = 0xFF;
                            tbl[i](&ev, arg, h->id);
                            ret = 1;
                            if (D_800C3BB8) {
                                goto end;
                            }
                        }
                    } else if (old & D_800C3BC4[i]) {
                        D_800C3C6C[port] &= ~D_800C3BC4[i];
                        ev.val = 0;
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (D_800C3BB8) {
                            goto end;
                        }
                    }
                } else {
                    D_800C3C6C[port] |= D_800C3BC4[i] & a->buttons;
                }
            } else if (a->buttons & D_800C3BC4[i]) {
                ret = 1;
            }
        }
        if (!test) {
            if (h->axis[0] != 0) {
                ev.val = a->xC;
                h->axis[0](&ev, arg, h->id);
            }
            if (h->axis[1] != 0) {
                ev.val = a->x10;
                h->axis[1](&ev, arg, h->id);
            }
            if (h->axis[2] != 0) {
                ev.val = a->x4;
                h->axis[2](&ev, arg, h->id);
            }
            if (h->axis[3] != 0) {
                ev.val = a->x8;
                h->axis[3](&ev, arg, h->id);
            }
        }
    } else {
        D_800DE410 = func_800AE964(port);
    }
end:
    return ret;
}
