/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * starting the pads (and taking the controllers found), and stopping them.
 * Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int D_801BFE3C; /* started */
extern int D_801CE778;

int func_8013E9A8(int a, int n);
PadTypes *func_8013EB30(void);
int func_8013EAE0(void);

/* Starts the pads (func_8013E9A8's arguments), then takes the controllers
 * found (the game's func_800AEBF0). */
int func_8013F188(int a, int n) {
    if (func_8013E9A8(a, n) == 0) {
        return 0;
    }
    D_801CE778 = (int)func_8013EB30();
    D_801BFE3C = 1;
    return 1;
}

/* Stops the pads if func_8013F188 started them. */
int func_8013F1D0(void) {
    if (D_801BFE3C != 0) {
        D_801BFE3C = 0;
        return func_8013EAE0();
    }
    return 0;
}
