/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the analog sticks' scale, centre and dead zone for every port (the game's
 * InputSetAnalogScale, InputSetAnalogCentre, InputSetDeadZone). Not Sony's code; GCC 2.8.1,
 * as the Makefile says. */

#include "input.h"

extern int gInputPortCount; /* ports in use */
extern int gInputDeadZone[][4];
extern int gInputScale[][4];
extern int gInputCentre[][4];

int InputSetAnalogScale(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < gInputPortCount; i++) {
        gInputScale[i][0] = a;
        gInputScale[i][1] = b;
        gInputScale[i][2] = c;
        gInputScale[i][3] = d;
    }
    return 1;
}

int InputSetAnalogCentre(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < gInputPortCount; i++) {
        gInputCentre[i][0] = a;
        gInputCentre[i][1] = b;
        gInputCentre[i][2] = c;
        gInputCentre[i][3] = d;
    }
    return 1;
}

int InputSetDeadZone(int a, int b, int c, int d) {
    int i;
    for (i = 0; i < gInputPortCount; i++) {
        gInputDeadZone[i][0] = a;
        gInputDeadZone[i][1] = b;
        gInputDeadZone[i][2] = c;
        gInputDeadZone[i][3] = d;
    }
    return 1;
}
