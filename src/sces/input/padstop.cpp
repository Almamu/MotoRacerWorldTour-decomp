/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): stopping the pads (the game's
 * Input::Stop, without the memory cards), and the setter of the flag that stops
 * at the first callback (where the game has InputRumble::SetModes). GCC 2.8.1,
 * as the Makefile says. */

#include "input.h"
#include <libpad.h>

int Input::Stop(void) {
  if (s_started == 0) {
    return 0;
  }
  PadStopCom();
  s_started = 0;
  return 1;
}

void InputEvents::SetStopAtFirst(int stop) { s_stopAtFirst = stop; }
