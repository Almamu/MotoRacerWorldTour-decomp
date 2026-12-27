/* The game's pad layer (its second object, lib/psyq/langimg/input/): the analog buttons all released to a handler, the mode mask, the number of ports, and switching from one handler to another.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

void InputAnalogRelease(int port, H *h, int arg) {
    Ev ev;
    unsigned int i;
    unsigned short old;

    i = 0;
    port &= 0xF;
    old = gInputAnalog[port];
    ev.cur = 0;
    ev.pressed = 0;
    ev.released = old;
    ev.old = old;
    do {
        if (h->ana[i] != 0 && (gInputAnalog[port] & gInputButtonBits[i])) {
            ev.val = 0;
            gInputAnalog[port] &= ~gInputButtonBits[i];
            h->ana[i](&ev, arg, h->id);
        }
        i++;
    } while (i < 17);
    ev.val = 0;
    if (h->axis[0] != 0) {
        h->axis[0](&ev, arg, h->id);
    }
    if (h->axis[1] != 0) {
        h->axis[1](&ev, arg, h->id);
    }
    if (h->axis[2] != 0) {
        h->axis[2](&ev, arg, h->id);
    }
    if (h->axis[3] != 0) {
        h->axis[3](&ev, arg, h->id);
    }
}

void InputSetModes(int flags) {
    gInputModes = flags;
}

int InputSetPortCount(int n) {
    int i;

    if (gInputStarted == 0 || n >= 3) {
        return 0;
    }
    gInputPortCount = n;
    for (i = n; i < 2; i++) {
        gInputDigital[i] = 0;
        gInputAnalog[i] = 0;
    }
    return 1;
}

void InputReleaseAll(H *h, int arg) {
    int i;

    for (i = 0; i < gInputPortCount; i++) {
        if ((gInputPollMask >> i) & 1) {
            switch (gInputPads.type[i]) {
            case 4:
                if (gInputModes & 4) {
                    InputDigitalRelease(i, &h[i], arg);
                }
                gInputDigital[i] = 0;
                break;
            case 7:
                if (gInputModes & 0x10) {
                    InputAnalogRelease(i, &h[i], arg);
                }
                gInputAnalog[i] = 0;
                break;
            }
        }
    }
}
