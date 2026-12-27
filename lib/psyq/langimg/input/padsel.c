/* The game's pad layer (its second object, lib/psyq/langimg/input/): the analog buttons all released to a handler, the mode mask, the number of ports, and switching from one handler to another.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

void func_800AFA24(int port, H *h, int arg) {
    Ev ev;
    unsigned int i;
    unsigned short old;

    i = 0;
    port &= 0xF;
    old = D_800C3C6C[port];
    ev.cur = 0;
    ev.pressed = 0;
    ev.released = old;
    ev.old = old;
    do {
        if (h->ana[i] != 0 && (D_800C3C6C[port] & D_800C3BC4[i])) {
            ev.val = 0;
            D_800C3C6C[port] &= ~D_800C3BC4[i];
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

void func_800AFB8C(int flags) {
    D_800C3C74 = flags;
}

int func_800AFB98(int n) {
    int i;

    if (D_800C3BB0 == 0 || n >= 3) {
        return 0;
    }
    D_800DE360 = n;
    for (i = n; i < 2; i++) {
        D_800C3C68[i] = 0;
        D_800C3C6C[i] = 0;
    }
    return 1;
}

void func_800AFC0C(H *h, int arg) {
    int i;

    for (i = 0; i < D_800DE360; i++) {
        if ((D_800C3C70 >> i) & 1) {
            switch (D_800DE340.type[i]) {
            case 4:
                if (D_800C3C74 & 4) {
                    func_800AF608(i, &h[i], arg);
                }
                D_800C3C68[i] = 0;
                break;
            case 7:
                if (D_800C3C74 & 0x10) {
                    func_800AFA24(i, &h[i], arg);
                }
                D_800C3C6C[i] = 0;
                break;
            }
        }
    }
}
