/* The game's pad layer (its second object, lib/psyq/langimg/input/): the analog sticks: the buttons and the four axes, centred, past the dead zone and scaled.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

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
