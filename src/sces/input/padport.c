/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the controllers found, each port's
 * type, and its buffer (the game's InputFindPads, InputCheckPort,
 * InputPortBuf).  GCC 2.8.1, as the Makefile says. */

#include "input.h"

/* The controllers found, and each port's type. */
InputPads *InputFindPads(void) {
  int i;
  if (gInputStarted == 0) {
    return 0;
  }
  gInputPads.count = 0;
  for (i = 0; i < INPUT_PORTS; i++) {
    gInputPads.type[i] = INPUT_TYPE_NONE;
    gInputToldTypes.type[i] = INPUT_TYPE_NONE;
  }
  if (gInputBufs[0].status == 0) {
    gInputPads.count++;
    gInputPads.type[0] = gInputBufs[0].type >> INPUT_TYPE_SHIFT;
  }
  if (gInputBufs[1].status == 0) {
    gInputPads.count++;
    gInputPads.type[1] = gInputBufs[1].type >> INPUT_TYPE_SHIFT;
  }
  return &gInputPads;
}

/* A port's type, again. */
InputPads *InputCheckPort(int port) {
  if (gInputStarted == 0) {
    return 0;
  }
  gInputPads.type[port] = INPUT_TYPE_NONE;
  if (gInputBufs[port].status == 0) {
    gInputPads.type[port] = gInputBufs[port].type >> INPUT_TYPE_SHIFT;
  }
  return &gInputPads;
}

/* A port's buffer, if a controller answered there. */
PadBuf *InputPortBuf(int port) {
  if (gInputStarted == 0) {
    return 0;
  }
  if (port > gInputPortCount - 1 || port < 0) {
    return 0;
  }
  if (gInputPortBufs[port].status == 0) {
    return &gInputPortBufs[port];
  }
  return 0;
}
