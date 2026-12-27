/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the analog sticks' scale, centre and dead zone for every port (the game's
 * InputSetAnalogScale, InputSetAnalogCentre, InputSetDeadZone). Not Sony's code; GCC 2.8.1,
 * as the Makefile says. */

#include "input.h"

extern int D_801CE6E0; /* ports in use */
extern int D_801CE700[][4];
extern int D_801CE720[][4];
extern int D_801CE758[][4];

int func_8013EDE4(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < D_801CE6E0; i++) {
        D_801CE720[i][0] = a;
        D_801CE720[i][1] = b;
        D_801CE720[i][2] = c;
        D_801CE720[i][3] = d;
    }
    return 1;
}

int func_8013EE2C(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < D_801CE6E0; i++) {
        D_801CE758[i][0] = a;
        D_801CE758[i][1] = b;
        D_801CE758[i][2] = c;
        D_801CE758[i][3] = d;
    }
    return 1;
}

int func_8013EE74(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < D_801CE6E0; i++) {
        D_801CE700[i][0] = a;
        D_801CE700[i][1] = b;
        D_801CE700[i][2] = c;
        D_801CE700[i][3] = d;
    }
    return 1;
}
