/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the analog buttons' and axes' events
 * to a handler's callbacks (the game's InputAnalogEvents, without its test
 * flag).  GCC 2.8.1, as the Makefile says. */

#include "input.h"

int InputAnalogEvents(int port, InputHandler *handler, void *context) {
  Ev event;
  int handled;
  unsigned int i;
  InputCallback *callbacks;
  unsigned short previous;
  InputAnalog *analog;

  handled = 0;
  previous = gInputAnalogHeld[port];
  port &= 0xF;
  analog = InputReadAnalog(port);
  event.cur = analog->buttons;
  event.pressed = analog->buttons & (previous ^ analog->buttons);
  event.released = previous & (previous ^ analog->buttons);
  event.old = previous;
  event.port = port;
  callbacks = handler->analog;
  if (analog != 0) {
    if (handler->analogChanged != 0) {
      handler->analogChanged(&event, context, handler->user);
    }
    /* one past the analog callbacks: the first axis', whose button (past
     * gInputButtonBits, a multitap port's 0) is never held */
    for (i = 0; i < INPUT_ANALOG_KEYS + 1; i++) {
      if (callbacks[i] != 0) {
        if (analog->buttons & gInputButtonBits[i]) {
          if (previous & gInputButtonBits[i]) {
            event.val = INPUT_HELD;
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (gInputStopAtFirst) {
              goto end;
            }
          } else {
            event.val = INPUT_PRESSED;
            gInputAnalogHeld[port] |= gInputButtonBits[i];
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (gInputStopAtFirst) {
              goto end;
            }
          }
        } else if (previous & gInputButtonBits[i]) {
          event.val = INPUT_RELEASED;
          gInputAnalogHeld[port] &= ~gInputButtonBits[i];
          callbacks[i](&event, context, handler->user);
          handled = 1;
          if (gInputStopAtFirst) {
            goto end;
          }
        }
      } else {
        gInputAnalogHeld[port] |= gInputButtonBits[i] & analog->buttons;
      }
    }
    if (handler->axis[INPUT_AXIS_LEFT_X] != 0) {
      event.val = analog->leftX;
      handler->axis[INPUT_AXIS_LEFT_X](&event, context, handler->user);
    }
    if (handler->axis[INPUT_AXIS_LEFT_Y] != 0) {
      event.val = analog->leftY;
      handler->axis[INPUT_AXIS_LEFT_Y](&event, context, handler->user);
    }
    if (handler->axis[INPUT_AXIS_RIGHT_X] != 0) {
      event.val = analog->rightX;
      handler->axis[INPUT_AXIS_RIGHT_X](&event, context, handler->user);
    }
    if (handler->axis[INPUT_AXIS_RIGHT_Y] != 0) {
      event.val = analog->rightY;
      handler->axis[INPUT_AXIS_RIGHT_Y](&event, context, handler->user);
    }
  } else {
    gInputLastPads = InputCheckPort(port);
  }
end:
  return handled;
}
