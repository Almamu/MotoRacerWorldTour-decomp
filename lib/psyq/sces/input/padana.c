/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the analog sticks: the buttons and the four axes, centred, past the dead
 * zone and scaled (the game's InputReadAnalog). Not Sony's code; GCC 2.8.1, as
 * the Makefile says. */

#include "pad2.h"

extern int gInputDeadZone[][4]; /* dead zones */
extern int gInputScale[][4];    /* divisors */
extern Ana D_801CE740;
extern int gInputCentre[][4]; /* centres */

PadBuf *InputPortBuf(int p);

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
        D_801CE740.buttons = ~*(unsigned short *)d;

        v = d[4] - gInputCentre[port][0];
        if (v < -gInputDeadZone[port][0]) {
            v += gInputDeadZone[port][0];
        } else if (gInputDeadZone[port][0] < v) {
            v -= gInputDeadZone[port][0];
        } else {
            v = 0;
        }
        D_801CE740.xC = (v << 8) / gInputScale[port][0];

        v = d[5] - gInputCentre[port][1];
        if (v < -gInputDeadZone[port][1]) {
            v += gInputDeadZone[port][1];
        } else if (gInputDeadZone[port][1] < v) {
            v -= gInputDeadZone[port][1];
        } else {
            v = 0;
        }
        D_801CE740.x10 = (v << 8) / gInputScale[port][1];

        v = d[2] - gInputCentre[port][2];
        if (v < -gInputDeadZone[port][2]) {
            v += gInputDeadZone[port][2];
        } else if (gInputDeadZone[port][2] < v) {
            v -= gInputDeadZone[port][2];
        } else {
            v = 0;
        }
        D_801CE740.x4 = (v << 8) / gInputScale[port][2];

        v = d[3] - gInputCentre[port][3];
        if (v < -gInputDeadZone[port][3]) {
            v += gInputDeadZone[port][3];
        } else if (gInputDeadZone[port][3] < v) {
            v -= gInputDeadZone[port][3];
        } else {
            v = 0;
        }
        D_801CE740.x8 = (v << 8) / gInputScale[port][3];
        return &D_801CE740;
    }
    return 0;
}
