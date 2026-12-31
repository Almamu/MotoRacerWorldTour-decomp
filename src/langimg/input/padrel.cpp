/* The game's pad layer (its second object, src/langimg/input/): the
 * digital buttons all released to a handler, and the analog buttons' presses
 * and releases and the axes to its callbacks. GCC 2.91.66
 * (docs/source_files.md, "The pad layer"). */

#include "input.h"

void InputEvents::ReleaseDigital(int port, InputHandler *handler,
                                 void *context) {
  Ev event;
  unsigned int i;
  unsigned short previous;

  i = 0;
  port &= 0xF;
  previous = s_digitalHeld[port];
  event.held = 0;
  event.pressed = 0;
  event.released = previous;
  event.heldBefore = previous;
  do {
    if (handler->digital[i] != 0 && (s_digitalHeld[port] & s_buttonBits[i])) {
      event.value = INPUT_RELEASED;
      s_digitalHeld[port] &= ~s_buttonBits[i];
      handler->digital[i](&event, context, handler->user);
    }
    i++;
  } while (i < INPUT_DIGITAL_KEYS);
}

int InputEvents::Analog(int port, InputHandler *handler, void *context,
                        int test) {
  Ev event;
  int handled;
  unsigned int i;
  InputCallback *callbacks;
  int previous;
  InputAnalog *analog;

  handled = 0;
  previous = s_analogHeld[port];
  port &= 0xF;
  analog = InputSticks::Read(port);
  event.held = analog->buttons;
  event.pressed = analog->buttons & (analog->buttons ^ previous);
  event.released = previous & (analog->buttons ^ previous);
  event.heldBefore = previous;
  event.port = port;
  if (analog != 0) {
    if (!test) {
      callbacks = handler->analog;
      if (handler->analogChanged != 0) {
        handler->analogChanged(&event, context, handler->user);
      }
    }
    /* one past the analog callbacks: the first axis', whose button (past
     * s_buttonBits, a multitap port's 0) is never held */
    for (i = 0; i < INPUT_ANALOG_KEYS + 1; i++) {
      if (!test) {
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
              s_analogHeld[port] |= s_buttonBits[i];
              event.value = INPUT_PRESSED;
              callbacks[i](&event, context, handler->user);
              handled = 1;
              if (s_stopAtFirst) {
                goto end;
              }
            }
          } else if (previous & s_buttonBits[i]) {
            s_analogHeld[port] &= ~s_buttonBits[i];
            event.value = INPUT_RELEASED;
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (s_stopAtFirst) {
              goto end;
            }
          }
        } else {
          s_analogHeld[port] |= s_buttonBits[i] & analog->buttons;
        }
      } else if (analog->buttons & s_buttonBits[i]) {
        handled = 1;
      }
    }
    if (!test) {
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
    }
  } else {
    s_lastPads = Input::CheckPort(port);
  }
end:
  return handled;
}
