/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): starting the pads (and taking the
 * controllers found), and stopping them. GCC 2.8.1, as the Makefile says. */

#include "input.h"

/* Starts the pads (Input::Start's arguments), then takes the controllers
 * found (the game's Input::Init). */
int Input::Init(int multitap, int ports) {
  if (Start(multitap, ports) == 0) {
    return 0;
  }
  InputEvents::s_lastPads = FindPads();
  s_ready = 1;
  return 1;
}

/* Stops the pads if Input::Init started them. */
int Input::Quit(void) {
  if (s_ready != 0) {
    s_ready = 0;
    return Stop();
  }
  return 0;
}
