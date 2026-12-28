/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * stopping the pads (the game's InputStop, without the memory cards), and a flag's setter (InputSetRumbleModes). Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int gInputStarted; /* started */
extern int D_801BFDA0;

void InputStopCom(void);

int InputStop(void) {
    if (gInputStarted == 0) {
        return 0;
    }
    InputStopCom();
    gInputStarted = 0;
    return 1;
}

void func_8013EB24(int a) {
    D_801BFDA0 = a;
}
