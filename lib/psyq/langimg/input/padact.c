/* The developers' pad layer, the start of its second object (after libcard's
 * END): the analog sticks' scale, centre and dead zone for every port. Not
 * Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "input.h"

extern int D_800DE360; /* ports in use */
extern int D_800DE398[][4];
extern int D_800DE3B8[][4];
extern int D_800DE3F0[][4];

int func_800AEFE4(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < D_800DE360; i++) {
        D_800DE3B8[i][0] = a;
        D_800DE3B8[i][1] = b;
        D_800DE3B8[i][2] = c;
        D_800DE3B8[i][3] = d;
    }
    return 1;
}

int func_800AF048(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < D_800DE360; i++) {
        D_800DE3F0[i][0] = a;
        D_800DE3F0[i][1] = b;
        D_800DE3F0[i][2] = c;
        D_800DE3F0[i][3] = d;
    }
    return 1;
}

int func_800AF0AC(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < D_800DE360; i++) {
        D_800DE398[i][0] = a;
        D_800DE398[i][1] = b;
        D_800DE398[i][2] = c;
        D_800DE398[i][3] = d;
    }
    return 1;
}
