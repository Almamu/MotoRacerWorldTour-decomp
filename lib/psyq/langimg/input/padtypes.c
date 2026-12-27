/* The game's pad layer (its second object, lib/psyq/langimg/input/): the ports' controller types checked again, and a port's buttons.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

int func_800B0064(void) {
    int i;
    int ret;

    ret = 0;
    if (D_800C3C64 == 0) {
        return 0;
    }
    for (i = 0; i < D_800DE360; i++) {
        if ((D_800C3C70 >> i) & 1) {
            switch (D_800DE340.type[i]) {
            case 4:
                if (D_800C3C74 & 4) {
                    if (func_800AF3A8(i, 0, 0, 1)) {
                        ret = 1;
                    }
                }
                break;
            case 7:
                if (D_800C3C74 & 0x10) {
                    if (func_800AF700(i, 0, 0, 1)) {
                        ret = 1;
                    }
                }
                break;
            default:
                D_800DE410 = func_800AE964(i);
                break;
            }
        }
    }
    return ret ^ 1;
}

unsigned short *func_800B01A0(int port, int digital) {
    PadBuf *p;
    int type;
    int flags;
    int ok;
    int hi;
    int lo;

    p = func_800AEA30(port);
    if (p == 0) {
        return 0;
    }
    type = p->type >> 4;
    flags = D_800C3C74;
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
    D_800DE418 = ~(hi | lo);
    return &D_800DE418;
}
