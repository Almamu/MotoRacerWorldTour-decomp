/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md): sets port p's main mode, retrying for 100 frames (the
 * game's InputSetMainMode, another loop). Not Sony's code; GCC 2.8.1, as the
 * Makefile says. */

#include "input.h"
#include <libetc.h>
#include <libpad.h>

extern int gInputPorts[2]; /* the ports' numbers */

int InputSetMainMode(int p, int mode) {
  int n = 100;
  int r = PadInfoMode(gInputPorts[p], InfoModeCurExID, 0);
  if (r != 0) {
    do {
      if (PadSetMainMode(gInputPorts[p], mode, 0) != 0) {
        return r;
      }
      VSync(10);
    } while (--n >= 0);
    r = -1;
  }
  return r;
}
