/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the analog buttons all released to a
 * handler, and its axes told (the game's InputEvents::ReleaseAnalog).
 * GCC 2.8.1, as the Makefile says.
 */

#include "input.h"

void InputEvents::ReleaseAnalog(int port, InputHandler *handler,
                                void *context) {
  Ev event;
  unsigned int i;
  InputCallback *callbacks;

  i = 0;
  port &= 0xF;
  callbacks = handler->analog;
  event.held = 0;
  event.pressed = 0;
  event.released = s_analogHeld[port];
  event.heldBefore = s_analogHeld[port];
  do {
    if (callbacks[i] != 0 && (s_analogHeld[port] & s_buttonBits[i])) {
      event.value = INPUT_RELEASED;
      s_analogHeld[port] &= ~s_buttonBits[i];
      callbacks[i](&event, context, handler->user);
    }
    i++;
    /* one past the analog callbacks: the first axis', whose button (past
     * s_buttonBits, a multitap port's 0) is never held */
  } while (i < INPUT_ANALOG_KEYS + 1);
  event.value = INPUT_RELEASED;
  if (handler->axis[INPUT_AXIS_LEFT_X] != 0) {
    handler->axis[INPUT_AXIS_LEFT_X](&event, context, handler->user);
  }
  if (handler->axis[INPUT_AXIS_LEFT_Y] != 0) {
    handler->axis[INPUT_AXIS_LEFT_Y](&event, context, handler->user);
  }
  if (handler->axis[INPUT_AXIS_RIGHT_X] != 0) {
    handler->axis[INPUT_AXIS_RIGHT_X](&event, context, handler->user);
  }
  if (handler->axis[INPUT_AXIS_RIGHT_Y] != 0) {
    handler->axis[INPUT_AXIS_RIGHT_Y](&event, context, handler->user);
  }
}
