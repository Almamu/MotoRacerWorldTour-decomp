/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * stops the pads if func_8013F188 started them. Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int D_801BFE3C;

int func_8013EAE0(void);

int func_8013F1D0(void) {
    if (D_801BFE3C != 0) {
        D_801BFE3C = 0;
        return func_8013EAE0();
    }
    return 0;
}
