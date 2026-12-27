/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * port p's controller mode (the game's func_800AE7C8). Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int D_801CE6D8[2]; /* the ports' numbers */

int func_8013E8D4(int p) {
    return PadInfoMode(D_801CE6D8[p], 3, 0);
}
