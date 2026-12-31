/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): sets port p's main mode, retrying
 * for 100 frames (the game's InputSetMainMode, another loop). GCC 2.8.1, as the
 * Makefile says. */

#include "input.h"
#include <libetc.h>
#include <libpad.h>

int InputSetMainMode(int port, int mode) {
  int triesLeft = INPUT_MAIN_MODE_TRIES;
  int result = PadInfoMode(gInputPorts.port[port], InfoModeCurExID, 0);
  if (result != 0) {
    do {
      if (PadSetMainMode(gInputPorts.port[port], mode, 0) != 0) {
        return result;
      }
      VSync(INPUT_MAIN_MODE_WAIT);
    } while (--triesLeft >= 0);
    result = -1;
  }
  return result;
}
