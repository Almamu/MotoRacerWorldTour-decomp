/* The game's pad layer (its second object, lib/psyq/langimg/input/): the analog sticks: the buttons and the four axes, centred, past the dead zone and scaled, and the digital buttons' presses and releases to a handler's callbacks.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

/* The second object's data, defined in its first module as the original laid
 * it out: .data (0x800C3C64-0x800C3C80, after libcard's), then .bss
 * (0x800DE398-0x800DE420, after libcard's; GCC writes the uninitialized ones
 * in the order they're first declared, pad2.h's). A word nothing reads is a
 * variable of its own. */
int D_800C3C64 = 0;
unsigned short D_800C3C68[2] = {0, 0}; /* each port's digital buttons */
unsigned short D_800C3C6C[2] = {0, 0}; /* each port's analog buttons */
unsigned char D_800C3C70 = 0xFF;       /* the ports to poll */
int D_800C3C74 = 0xFFFF;               /* the modes taken */
void *D_800C3C78 = 0;                  /* the handlers last polled */
int D_800C3C7C = 3;

int D_800DE398[2][4]; /* dead zones */
int D_800DE3B8[2][4]; /* divisors */
Ana D_800DE3D8;       /* the analog stick's state */
int D_800DE3EC;
int D_800DE3F0[2][4]; /* centres */
int D_800DE410;
int D_800DE414;
unsigned short D_800DE418;
unsigned short D_800DE41A[3];

Ana *func_800AF110(int port) {
    PadBuf *p;
    unsigned char *d;
    int v;

    p = func_800AEA30(port);
    if (p != 0) {
        if ((p->type >> 4) != 7) {
            return 0;
        }
        port &= 0xF;
        d = p->data;
        D_800DE3D8.buttons = ~*(unsigned short *)d;

        v = d[4] - D_800DE3F0[port][0];
        if (v < -D_800DE398[port][0]) {
            v += D_800DE398[port][0];
        } else if (D_800DE398[port][0] < v) {
            v -= D_800DE398[port][0];
        } else {
            v = 0;
        }
        D_800DE3D8.xC = (v << 8) / D_800DE3B8[port][0];

        v = d[5] - D_800DE3F0[port][1];
        if (v < -D_800DE398[port][1]) {
            v += D_800DE398[port][1];
        } else if (D_800DE398[port][1] < v) {
            v -= D_800DE398[port][1];
        } else {
            v = 0;
        }
        D_800DE3D8.x10 = (v << 8) / D_800DE3B8[port][1];

        v = d[2] - D_800DE3F0[port][2];
        if (v < -D_800DE398[port][2]) {
            v += D_800DE398[port][2];
        } else if (D_800DE398[port][2] < v) {
            v -= D_800DE398[port][2];
        } else {
            v = 0;
        }
        D_800DE3D8.x4 = (v << 8) / D_800DE3B8[port][2];

        v = d[3] - D_800DE3F0[port][3];
        if (v < -D_800DE398[port][3]) {
            v += D_800DE398[port][3];
        } else if (D_800DE398[port][3] < v) {
            v -= D_800DE398[port][3];
        } else {
            v = 0;
        }
        D_800DE3D8.x8 = (v << 8) / D_800DE3B8[port][3];
        return &D_800DE3D8;
    }
    return 0;
}
int func_800AF3A8(int port, H *h, int arg, int test) {
    Ev ev;
    int ret;
    unsigned int i;
    Cb *tbl;
    unsigned short old;
    unsigned short cur;
    unsigned short *b;

    ret = 0;
    old = D_800C3C68[port];
    b = func_800B01A0(port, 1);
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
                    if (cur & D_800C3BC4[i]) {
                        if (old & D_800C3BC4[i]) {
                            ev.val = 0xFE;
                            tbl[i](&ev, arg, h->id);
                            ret = 1;
                            if (D_800C3BB8) {
                                break;
                            }
                        } else {
                            D_800C3C68[port] |= D_800C3BC4[i];
                            ev.val = 0xFF;
                            tbl[i](&ev, arg, h->id);
                            ret = 1;
                            if (D_800C3BB8) {
                                break;
                            }
                        }
                    } else if (old & D_800C3BC4[i]) {
                        D_800C3C68[port] &= ~D_800C3BC4[i];
                        ev.val = 0;
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (D_800C3BB8) {
                            break;
                        }
                    }
                } else {
                    D_800C3C68[port] |= cur & D_800C3BC4[i];
                }
            } else if (cur & D_800C3BC4[i]) {
                ret = 1;
            }
        }
    } else {
        D_800DE410 = func_800AE964(port);
    }
    return ret;
}
