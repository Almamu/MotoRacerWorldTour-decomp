/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * starting the pads (and taking the controllers found), and stopping them.
 * Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int D_801BFE3C; /* started */
extern int D_801CE778;

int InputStart(int a, int n);
PadTypes *InputFindPads(void);
int InputStop(void);

/* Starts the pads (InputStart's arguments), then takes the controllers
 * found (the game's InputInit). */
int InputInit(int a, int n) {
    if (InputStart(a, n) == 0) {
        return 0;
    }
    D_801CE778 = (int)InputFindPads();
    D_801BFE3C = 1;
    return 1;
}

/* Stops the pads if InputInit started them. */
int func_8013F1D0(void) {
    if (D_801BFE3C != 0) {
        D_801BFE3C = 0;
        return InputStop();
    }
    return 0;
}
