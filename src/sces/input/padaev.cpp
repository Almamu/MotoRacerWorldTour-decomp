/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the analog buttons' and axes' events
 * to a handler's callbacks (the game's InputEvents::Analog, without its test
 * flag).  GCC 2.8.1, as the Makefile says. */

#include "input.h"

int InputEvents::Analog(int port, InputHandler *handler, void *context) {
  Ev event;
  int handled;
  unsigned int i;
  InputCallback *callbacks;
  unsigned short previous;
  InputAnalog *analog;

  handled = 0;
  previous = s_analogHeld[port];
  port &= 0xF;
  analog = InputSticks::Read(port);
  event.held = analog->buttons;
  event.pressed = analog->buttons & (previous ^ analog->buttons);
  event.released = previous & (previous ^ analog->buttons);
  event.heldBefore = previous;
  event.port = port;
  callbacks = handler->analog;
  if (analog != 0) {
    if (handler->analogChanged != 0) {
      handler->analogChanged(&event, context, handler->user);
    }
    /* one past the analog callbacks: the first axis', whose button (past
     * s_buttonBits, a multitap port's 0) is never held */
    for (i = 0; i < INPUT_ANALOG_KEYS + 1; i++) {
      if (callbacks[i] != 0) {
        if (analog->buttons & s_buttonBits[i]) {
          if (previous & s_buttonBits[i]) {
            event.value = INPUT_HELD;
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (s_stopAtFirst) {
              goto end;
            }
          } else {
            event.value = INPUT_PRESSED;
            s_analogHeld[port] |= s_buttonBits[i];
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (s_stopAtFirst) {
              goto end;
            }
          }
        } else if (previous & s_buttonBits[i]) {
          event.value = INPUT_RELEASED;
          s_analogHeld[port] &= ~s_buttonBits[i];
          callbacks[i](&event, context, handler->user);
          handled = 1;
          if (s_stopAtFirst) {
            goto end;
          }
        }
      } else {
        s_analogHeld[port] |= s_buttonBits[i] & analog->buttons;
      }
    }
    if (handler->axis[INPUT_AXIS_LEFT_X] != 0) {
      event.value = analog->leftX;
      handler->axis[INPUT_AXIS_LEFT_X](&event, context, handler->user);
    }
    if (handler->axis[INPUT_AXIS_LEFT_Y] != 0) {
      event.value = analog->leftY;
      handler->axis[INPUT_AXIS_LEFT_Y](&event, context, handler->user);
    }
    if (handler->axis[INPUT_AXIS_RIGHT_X] != 0) {
      event.value = analog->rightX;
      handler->axis[INPUT_AXIS_RIGHT_X](&event, context, handler->user);
    }
    if (handler->axis[INPUT_AXIS_RIGHT_Y] != 0) {
      event.value = analog->rightY;
      handler->axis[INPUT_AXIS_RIGHT_Y](&event, context, handler->user);
    }
  } else {
    s_lastPads = Input::CheckPort(port);
  }
end:
  return handled;
}
