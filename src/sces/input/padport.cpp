/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the controllers found, each port's
 * type, and its buffer (the game's Input::FindPads, Input::CheckPort,
 * Input::PortBuffer).  GCC 2.8.1, as the Makefile says. */

#include "input.h"

/* The controllers found, and each port's type. */
InputPads *Input::FindPads(void) {
  int i;
  if (s_started == 0) {
    return 0;
  }
  s_pads.count = 0;
  for (i = 0; i < INPUT_PORTS; i++) {
    s_pads.type[i] = INPUT_TYPE_NONE;
    s_toldTypes.type[i] = INPUT_TYPE_NONE;
  }
  if (s_bufs[0].status == 0) {
    s_pads.count++;
    s_pads.type[0] = s_bufs[0].type >> INPUT_TYPE_SHIFT;
  }
  if (s_bufs[1].status == 0) {
    s_pads.count++;
    s_pads.type[1] = s_bufs[1].type >> INPUT_TYPE_SHIFT;
  }
  return &s_pads;
}

/* A port's type, again. */
InputPads *Input::CheckPort(int port) {
  if (s_started == 0) {
    return 0;
  }
  s_pads.type[port] = INPUT_TYPE_NONE;
  if (s_bufs[port].status == 0) {
    s_pads.type[port] = s_bufs[port].type >> INPUT_TYPE_SHIFT;
  }
  return &s_pads;
}

/* A port's buffer, if a controller answered there. */
PadBuf *Input::PortBuffer(int port) {
  if (s_started == 0) {
    return 0;
  }
  if (port > s_portCount - 1 || port < 0) {
    return 0;
  }
  if (s_portBufs[port].status == 0) {
    return &s_portBufs[port];
  }
  return 0;
}
