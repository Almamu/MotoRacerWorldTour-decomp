/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): stopping the pads (the game's
 * InputStop, without the memory cards), and the setter of the flag that stops
 * at the first callback (where the game has InputSetRumbleModes). GCC 2.8.1, as
 * the Makefile says. */

#include "input.h"
#include <libpad.h>

int InputStop(void) {
  if (gInputStarted == 0) {
    return 0;
  }
  PadStopCom();
  gInputStarted = 0;
  return 1;
}

void InputSetStopAtFirst(int stop) { gInputStopAtFirst = stop; }
