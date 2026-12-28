/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the digital buttons' events to a handler's callbacks (the game's
 * InputDigitalEvents, without its test flag). Not Sony's code; GCC 2.8.1, as the
 * Makefile says. */

#include "pad2.h"

extern int D_801BFDA0;   /* stop at the first callback */
extern int D_801BFDAC[]; /* each button's bit */
extern unsigned short D_801BFE40[];
extern int D_801CE778;

unsigned short *InputButtons(int port, int digital);
int InputCheckPort(int port);

int func_8013F204(int port, H *h, int arg) {
    Ev ev;
    int ret;
    unsigned int i;
    Cb *tbl;
    unsigned short old;
    unsigned short cur;
    unsigned short *b;

    ret = 0;
    old = D_801BFE40[port];
    b = InputButtons(port, 1);
    port &= 0xF;
    cur = *b;
    ev.port = port;
    ev.cur = cur;
    ev.pressed = cur & (old ^ cur);
    ev.released = old & (old ^ cur);
    ev.old = old;
    tbl = h->dig;
    if (b != 0) {
        if (h->dig[14] != 0) {
            h->dig[14](&ev, arg, h->id);
        }
        for (i = 0; i < 15; i++) {
            if (tbl[i] != 0) {
                if (cur & D_801BFDAC[i]) {
                    if (old & D_801BFDAC[i]) {
                        ev.val = 0xFE;
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (D_801BFDA0) {
                            break;
                        }
                    } else {
                        ev.val = 0xFF;
                        D_801BFE40[port] |= D_801BFDAC[i];
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (D_801BFDA0) {
                            break;
                        }
                    }
                } else if (old & D_801BFDAC[i]) {
                    ev.val = 0;
                    D_801BFE40[port] &= ~D_801BFDAC[i];
                    tbl[i](&ev, arg, h->id);
                    ret = 1;
                    if (D_801BFDA0) {
                        break;
                    }
                }
            } else {
                D_801BFE40[port] |= cur & D_801BFDAC[i];
            }
        }
    } else {
        D_801CE778 = InputCheckPort(port);
    }
    return ret;
}
