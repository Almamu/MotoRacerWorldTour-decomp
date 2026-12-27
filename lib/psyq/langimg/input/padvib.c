/* The game's pad layer (its second object, lib/psyq/langimg/input/): which controllers vibrate, and setting their motors.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

void InputSetRumbleModes(int flags) {
    gInputRumbleModes = flags;
}

int InputCanRumble(int port) {
    PadBuf *base;
    PadBuf *p;
    int ret;

    base = gInputBufs;
    p = &base[port];

    ret = 0;
    if (p->status == 0) {
        if (PadInfoMode(gInputPorts[port], 2, 0) != 0) {
            ret = gInputRumbleModes & 1;
        } else if ((p->type >> 4) == 7) {
            if (gInputRumbleModes & 2) {
                ret = 1;
            }
        }
    }
    return ret;
}

int InputRumble(int port, int level) {
    PadBuf *base;
    PadBuf *p;

    if (gInputStarted == 0) {
        return 0;
    }
    base = gInputBufs;
    p = &base[port];
    if (p->status != 0) {
        return 0;
    }
    if (PadInfoMode(gInputPorts[port], 2, 0) != 0) {
        if (gInputRumbleModes & 1) {
            gInputMotors[port] = level;
        }
        return 1;
    }
    if ((p->type >> 4) == 7) {
        if (gInputRumbleModes & 2) {
            gInputMotors[port] = ((level & 1) << 8) | 0x40;
        }
        return 1;
    }
    gInputMotors[port] = 0;
    return 0;
}
