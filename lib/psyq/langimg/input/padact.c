/* The developers' pad layer, the start of its second object (after libcard's
 * END): the analog sticks' scale, centre and dead zone for every port. Not
 * Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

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
