/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * starting and stopping libpad's communication (the game's InputStartCom, InputStopCom). Not Sony's code; Sony's GNU toolchain (cygnus-2.7.2-970404, binutils 2.8), as the Makefile says. */

#include "input.h"

void func_8013FD38(void) {
    PadStartCom();
}

void func_8013FD58(void) {
    PadStopCom();
}
