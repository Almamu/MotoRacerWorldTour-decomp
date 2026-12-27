/* The game's pad layer (its second object, lib/psyq/langimg/input/): the ports' controller types checked again.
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
            switch (D_800DE344[i]) {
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
