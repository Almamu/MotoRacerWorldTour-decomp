/* The game's pad layer (its second object, lib/psyq/langimg/input/): the digital buttons all released to a handler, and the analog buttons' presses and releases and the axes to its callbacks.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

void InputDigitalRelease(int port, H *h, int arg) {
    Ev ev;
    unsigned int i;
    unsigned short old;

    i = 0;
    port &= 0xF;
    old = gInputDigital[port];
    ev.cur = 0;
    ev.pressed = 0;
    ev.released = old;
    ev.old = old;
    do {
        if (h->dig[i] != 0 && (gInputDigital[port] & gInputButtonBits[i])) {
            ev.val = 0;
            gInputDigital[port] &= ~gInputButtonBits[i];
            h->dig[i](&ev, arg, h->id);
        }
        i++;
    } while (i < 15);
}

int InputAnalogEvents(int port, H *h, int arg, int test) {
    Ev ev;
    int ret;
    unsigned int i;
    Cb *tbl;
    int old;
    Ana *a;

    ret = 0;
    old = gInputAnalog[port];
    port &= 0xF;
    a = InputReadAnalog(port);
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
                    if (a->buttons & gInputButtonBits[i]) {
                        if (old & gInputButtonBits[i]) {
                            ev.val = 0xFE;
                            tbl[i](&ev, arg, h->id);
                            ret = 1;
                            if (gInputStopAtFirst) {
                                goto end;
                            }
                        } else {
                            gInputAnalog[port] |= gInputButtonBits[i];
                            ev.val = 0xFF;
                            tbl[i](&ev, arg, h->id);
                            ret = 1;
                            if (gInputStopAtFirst) {
                                goto end;
                            }
                        }
                    } else if (old & gInputButtonBits[i]) {
                        gInputAnalog[port] &= ~gInputButtonBits[i];
                        ev.val = 0;
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (gInputStopAtFirst) {
                            goto end;
                        }
                    }
                } else {
                    gInputAnalog[port] |= gInputButtonBits[i] & a->buttons;
                }
            } else if (a->buttons & gInputButtonBits[i]) {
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
        gInputLastPads = InputCheckPort(port);
    }
end:
    return ret;
}
