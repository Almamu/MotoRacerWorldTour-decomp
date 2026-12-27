/* The game's pad layer (its second object, lib/psyq/langimg/input/): the ports' controller types checked again, and a port's buttons.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

int InputNoneHeld(void) {
    int i;
    int ret;

    ret = 0;
    if (gInputReady == 0) {
        return 0;
    }
    for (i = 0; i < gInputPortCount; i++) {
        if ((gInputPollMask >> i) & 1) {
            switch (gInputPads.type[i]) {
            case 4:
                if (gInputModes & 4) {
                    if (InputDigitalEvents(i, 0, 0, 1)) {
                        ret = 1;
                    }
                }
                break;
            case 7:
                if (gInputModes & 0x10) {
                    if (InputAnalogEvents(i, 0, 0, 1)) {
                        ret = 1;
                    }
                }
                break;
            default:
                gInputLastPads = InputCheckPort(i);
                break;
            }
        }
    }
    return ret ^ 1;
}

unsigned short *InputButtons(int port, int digital) {
    PadBuf *p;
    int type;
    int flags;
    int ok;
    int hi;
    int lo;

    p = InputPortBuf(port);
    if (p == 0) {
        return 0;
    }
    type = p->type >> 4;
    flags = gInputModes;
    if (digital) {
        if (type != 4) {
            return 0;
        }
        ok = flags & 4;
    } else if (type == 4 && (ok = flags & 4)) {
    } else if (type == 5 && (ok = flags & 8)) {
    } else if (type != 7) {
        return 0;
    } else {
        ok = flags & 0x10;
    }
    if (!ok) {
        return 0;
    }
    hi = p->data[1] << 8;
    lo = p->data[0];
    gInputButtonsRead = ~(hi | lo);
    return &gInputButtonsRead;
}
