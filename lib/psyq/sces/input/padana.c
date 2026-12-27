/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the analog sticks: the buttons and the four axes, centred, past the dead
 * zone and scaled (the game's InputReadAnalog). Not Sony's code; GCC 2.8.1, as
 * the Makefile says. */

#include "pad2.h"

extern int D_801CE700[][4]; /* dead zones */
extern int D_801CE720[][4]; /* divisors */
extern Ana D_801CE740;
extern int D_801CE758[][4]; /* centres */

PadBuf *func_8013EC5C(int p);

Ana *func_8013EEBC(int port) {
    PadBuf *p;
    unsigned char *d;
    int v;

    p = func_8013EC5C(port);
    if (p != 0) {
        if ((p->type >> 4) != 7) {
            return 0;
        }
        port &= 0xF;
        d = p->data;
        D_801CE740.buttons = ~*(unsigned short *)d;

        v = d[4] - D_801CE758[port][0];
        if (v < -D_801CE700[port][0]) {
            v += D_801CE700[port][0];
        } else if (D_801CE700[port][0] < v) {
            v -= D_801CE700[port][0];
        } else {
            v = 0;
        }
        D_801CE740.xC = (v << 8) / D_801CE720[port][0];

        v = d[5] - D_801CE758[port][1];
        if (v < -D_801CE700[port][1]) {
            v += D_801CE700[port][1];
        } else if (D_801CE700[port][1] < v) {
            v -= D_801CE700[port][1];
        } else {
            v = 0;
        }
        D_801CE740.x10 = (v << 8) / D_801CE720[port][1];

        v = d[2] - D_801CE758[port][2];
        if (v < -D_801CE700[port][2]) {
            v += D_801CE700[port][2];
        } else if (D_801CE700[port][2] < v) {
            v -= D_801CE700[port][2];
        } else {
            v = 0;
        }
        D_801CE740.x4 = (v << 8) / D_801CE720[port][2];

        v = d[3] - D_801CE758[port][3];
        if (v < -D_801CE700[port][3]) {
            v += D_801CE700[port][3];
        } else if (D_801CE700[port][3] < v) {
            v -= D_801CE700[port][3];
        } else {
            v = 0;
        }
        D_801CE740.x8 = (v << 8) / D_801CE720[port][3];
        return &D_801CE740;
    }
    return 0;
}
