/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * sets port p's main mode, retrying for 100 frames (the game's func_800AE800, another loop). Not Sony's code; Sony's GNU toolchain (cygnus-2.7.2-970404, binutils 2.8), as the Makefile says. */

#include "input.h"

extern int D_801CE6D8[2]; /* the ports' numbers */

int func_8013E90C(int p, int mode) {
    int n = 100;
    int r = PadInfoMode(D_801CE6D8[p], 2, 0);
    if (r != 0) {
        do {
            if (PadSetMainMode(D_801CE6D8[p], mode, 0) != 0) {
                return r;
            }
            VSync(10);
        } while (--n >= 0);
        r = -1;
    }
    return r;
}
