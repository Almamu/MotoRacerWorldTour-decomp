/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): starting the pads (and taking the
 * controllers found), and stopping them. GCC 2.8.1, as the Makefile says. */

#include "input.h"

/* Starts the pads (InputStart's arguments), then takes the controllers
 * found (the game's InputInit). */
int InputInit(int multitap, int ports) {
  if (InputStart(multitap, ports) == 0) {
    return 0;
  }
  gInputLastPads = InputFindPads();
  gInputReady = 1;
  return 1;
}

/* Stops the pads if InputInit started them. */
int InputQuit(void) {
  if (gInputReady != 0) {
    gInputReady = 0;
    return InputStop();
  }
  return 0;
}
