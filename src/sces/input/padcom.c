/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md): starting and stopping libpad's communication (the
 * game's InputStartCom, InputStopCom). Not Sony's code; Sony's GNU toolchain
 * (cygnus-2.7.2-970404, binutils 2.8), as the Makefile says. */

#include "input.h"
#include <libpad.h>

void InputStartCom(void) { PadStartCom(); }

void InputStopCom(void) { PadStopCom(); }
