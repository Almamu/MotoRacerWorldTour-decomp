/* The game's pad layer (its second object, lib/psyq/langimg/input/): the analog sticks: the buttons and the four axes, centred, past the dead zone and scaled, and the digital buttons' presses and releases to a handler's callbacks.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

/* The second object's data, defined in its first module as the original laid
 * it out: .data (0x800C3C64-0x800C3C80, after libcard's), then .bss
 * (0x800DE398-0x800DE420, after libcard's; GCC writes the uninitialized ones
 * in the order they're first declared, pad2.h's). A word nothing reads is a
 * variable of its own. */
int gInputReady = 0;
unsigned short gInputDigital[2] = {0, 0}; /* each port's digital buttons */
unsigned short gInputAnalog[2] = {0, 0};  /* each port's analog buttons */
unsigned char gInputPollMask = 0xFF;      /* the ports to poll */
int gInputModes = 0xFFFF;                 /* the modes taken */
void *gInputHandlers = 0;                 /* the handlers last polled */
int gInputRumbleModes = 3;

int gInputDeadZone[2][4]; /* dead zones */
int gInputScale[2][4];    /* divisors */
Ana gInputAnalogState;    /* the analog stick's state */
int D_800DE3EC;
int gInputCentre[2][4]; /* centres */
int gInputLastPads;
int gInputHandlerArg;
unsigned short gInputButtonsRead;
unsigned short D_800DE41A[3];

Ana *InputReadAnalog(int port) {
    PadBuf *p;
    unsigned char *d;
    int v;

    p = InputPortBuf(port);
    if (p != 0) {
        if ((p->type >> 4) != 7) {
            return 0;
        }
        port &= 0xF;
        d = p->data;
        gInputAnalogState.buttons = ~*(unsigned short *)d;

        v = d[4] - gInputCentre[port][0];
        if (v < -gInputDeadZone[port][0]) {
            v += gInputDeadZone[port][0];
        } else if (gInputDeadZone[port][0] < v) {
            v -= gInputDeadZone[port][0];
        } else {
            v = 0;
        }
        gInputAnalogState.xC = (v << 8) / gInputScale[port][0];

        v = d[5] - gInputCentre[port][1];
        if (v < -gInputDeadZone[port][1]) {
            v += gInputDeadZone[port][1];
        } else if (gInputDeadZone[port][1] < v) {
            v -= gInputDeadZone[port][1];
        } else {
            v = 0;
        }
        gInputAnalogState.x10 = (v << 8) / gInputScale[port][1];

        v = d[2] - gInputCentre[port][2];
        if (v < -gInputDeadZone[port][2]) {
            v += gInputDeadZone[port][2];
        } else if (gInputDeadZone[port][2] < v) {
            v -= gInputDeadZone[port][2];
        } else {
            v = 0;
        }
        gInputAnalogState.x4 = (v << 8) / gInputScale[port][2];

        v = d[3] - gInputCentre[port][3];
        if (v < -gInputDeadZone[port][3]) {
            v += gInputDeadZone[port][3];
        } else if (gInputDeadZone[port][3] < v) {
            v -= gInputDeadZone[port][3];
        } else {
            v = 0;
        }
        gInputAnalogState.x8 = (v << 8) / gInputScale[port][3];
        return &gInputAnalogState;
    }
    return 0;
}
int InputDigitalEvents(int port, H *h, int arg, int test) {
    Ev ev;
    int ret;
    unsigned int i;
    Cb *tbl;
    unsigned short old;
    unsigned short cur;
    unsigned short *b;

    ret = 0;
    old = gInputDigital[port];
    b = InputButtons(port, 1);
    cur = *b;
    port &= 0xF;
    ev.port = port;
    ev.cur = cur;
    ev.pressed = cur & (old ^ cur);
    ev.released = old & (old ^ cur);
    ev.old = old;
    if (b != 0) {
        if (!test) {
            tbl = h->dig;
            if (h->dig[14] != 0) {
                h->dig[14](&ev, arg, h->id);
            }
        }
        for (i = 0; i < 15; i++) {
            if (!test) {
                if (tbl[i] != 0) {
                    if (cur & gInputButtonBits[i]) {
                        if (old & gInputButtonBits[i]) {
                            ev.val = 0xFE;
                            tbl[i](&ev, arg, h->id);
                            ret = 1;
                            if (gInputStopAtFirst) {
                                break;
                            }
                        } else {
                            gInputDigital[port] |= gInputButtonBits[i];
                            ev.val = 0xFF;
                            tbl[i](&ev, arg, h->id);
                            ret = 1;
                            if (gInputStopAtFirst) {
                                break;
                            }
                        }
                    } else if (old & gInputButtonBits[i]) {
                        gInputDigital[port] &= ~gInputButtonBits[i];
                        ev.val = 0;
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (gInputStopAtFirst) {
                            break;
                        }
                    }
                } else {
                    gInputDigital[port] |= cur & gInputButtonBits[i];
                }
            } else if (cur & gInputButtonBits[i]) {
                ret = 1;
            }
        }
    } else {
        gInputLastPads = InputCheckPort(port);
    }
    return ret;
}
