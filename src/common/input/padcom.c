/* The developers' pad layer, both executables' (one source): starting and
 * stopping libpad's communication, with Sony's GNU toolchain
 * (cygnus-2.7.2-970404, binutils 2.8), as the Makefile says
 * (docs/source_files.md, "The pad layer"). */

#include "input.h"
#include <libpad.h>

void InputStartCom(void) { PadStartCom(); }

void InputStopCom(void) { PadStopCom(); }
