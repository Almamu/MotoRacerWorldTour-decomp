/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * starting and stopping libpad's communication (the game's func_800B043C, func_800B045C). Not Sony's code; Sony's GNU toolchain (cygnus-2.7.2-970404, binutils 2.8), as the Makefile says. */

#include "input.h"

void func_8013FD38(void) {
    PadStartCom();
}

void func_8013FD58(void) {
    PadStopCom();
}
