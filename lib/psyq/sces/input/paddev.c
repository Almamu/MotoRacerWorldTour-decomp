/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the digital buttons' events to a handler's callbacks (the game's
 * InputDigitalEvents, without its test flag). Not Sony's code; GCC 2.8.1, as the
 * Makefile says. */

#include "pad2.h"

extern int gInputStopAtFirst;  /* stop at the first callback */
extern int gInputButtonBits[]; /* each button's bit */
extern unsigned short gInputDigital[];
extern int gInputLastPads;

unsigned short *InputButtons(int port, int digital);
int InputCheckPort(int port);

int InputDigitalEvents(int port, H *h, int arg) {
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
                if (cur & gInputButtonBits[i]) {
                    if (old & gInputButtonBits[i]) {
                        ev.val = 0xFE;
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (gInputStopAtFirst) {
                            break;
                        }
                    } else {
                        ev.val = 0xFF;
                        gInputDigital[port] |= gInputButtonBits[i];
                        tbl[i](&ev, arg, h->id);
                        ret = 1;
                        if (gInputStopAtFirst) {
                            break;
                        }
                    }
                } else if (old & gInputButtonBits[i]) {
                    ev.val = 0;
                    gInputDigital[port] &= ~gInputButtonBits[i];
                    tbl[i](&ev, arg, h->id);
                    ret = 1;
                    if (gInputStopAtFirst) {
                        break;
                    }
                }
            } else {
                gInputDigital[port] |= cur & gInputButtonBits[i];
            }
        }
    } else {
        gInputLastPads = InputCheckPort(port);
    }
    return ret;
}
