/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * stopping the pads (the game's InputStop, without the memory cards), and the setter of the flag that stops at the first callback (where the game has InputSetRumbleModes). Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int gInputStarted; /* started */
extern int gInputStopAtFirst;

void InputStopCom(void);

int InputStop(void) {
    if (gInputStarted == 0) {
        return 0;
    }
    InputStopCom();
    gInputStarted = 0;
    return 1;
}

void InputSetStopAtFirst(int a) {
    gInputStopAtFirst = a;
}
