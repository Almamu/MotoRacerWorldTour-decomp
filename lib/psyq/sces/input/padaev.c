/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the analog buttons' and axes' events to a handler's callbacks (the game's
 * InputAnalogEvents, without its test flag). Not Sony's code; GCC 2.8.1, as the
 * Makefile says. */

#include "pad2.h"

extern int D_801BFDA0;   /* stop at the first callback */
extern int D_801BFDAC[]; /* each button's bit */
extern unsigned short D_801BFE44[];
extern int D_801CE778;

Ana *InputReadAnalog(int port);
int InputCheckPort(int port);

int func_8013F4E0(int port, H *h, int arg) {
    Ev ev;
    int ret;
    unsigned int i;
    Cb *tbl;
    unsigned short old;
    Ana *a;

    ret = 0;
    old = D_801BFE44[port];
    port &= 0xF;
    a = InputReadAnalog(port);
    ev.cur = a->buttons;
    ev.pressed = a->buttons & (old ^ a->buttons);
    ev.released = old & (old ^ a->buttons);
    ev.old = old;
    ev.port = port;
    tbl = h->ana;
    if (a != 0) {
        if (h->anaAny != 0) {
            h->anaAny(&ev, arg, h->id);
        }
        for (i = 0; i < 17; i++) {
            if (tbl[i] != 0) {
                if (a->buttons & D_801BFDAC[i]) {
                    if (old & D_801BFDAC[i]) {
                        ev.val = 0xFE;
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (D_801BFDA0) {
                            goto end;
                        }
                    } else {
                        ev.val = 0xFF;
                        D_801BFE44[port] |= D_801BFDAC[i];
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (D_801BFDA0) {
                            goto end;
                        }
                    }
                } else if (old & D_801BFDAC[i]) {
                    ev.val = 0;
                    D_801BFE44[port] &= ~D_801BFDAC[i];
                    tbl[i](&ev, arg, h->id);
                    ret = 1;
                    if (D_801BFDA0) {
                        goto end;
                    }
                }
            } else {
                D_801BFE44[port] |= D_801BFDAC[i] & a->buttons;
            }
        }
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
    } else {
        D_801CE778 = InputCheckPort(port);
    }
end:
    return ret;
}
