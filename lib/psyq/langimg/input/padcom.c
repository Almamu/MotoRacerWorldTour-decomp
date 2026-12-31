/* The game's pad layer (its second object, lib/psyq/langimg/input/): starting
 * and stopping libpad's communication. Not Sony's code; Sony's GNU toolchain
 * (cygnus-2.7.2-970404, binutils 2.8), as the Makefile says
 * (docs/libraries.md). */

#include "pad2.h"
#include <libpad.h>

void InputStartCom(void) { PadStartCom(); }

void InputStopCom(void) { PadStopCom(); }
