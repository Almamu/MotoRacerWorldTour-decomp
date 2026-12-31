/* The game's pad layer (its second object, src/langimg/input/): the analog
 * buttons all released to a handler, the mode mask, the number of ports, and
 * switching from one handler to another. GCC 2.91.66
 * (docs/source_files.md, "The pad layer"). */

#include "input.h"

void InputEvents::ReleaseAnalog(int port, InputHandler *handler,
                                void *context) {
  Ev event;
  unsigned int i;
  unsigned short previous;

  i = 0;
  port &= 0xF;
  previous = s_analogHeld[port];
  event.held = 0;
  event.pressed = 0;
  event.released = previous;
  event.heldBefore = previous;
  do {
    if (handler->analog[i] != 0 && (s_analogHeld[port] & s_buttonBits[i])) {
      event.value = INPUT_RELEASED;
      s_analogHeld[port] &= ~s_buttonBits[i];
      handler->analog[i](&event, context, handler->user);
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

void Input::SetModes(int flags) { s_modes = flags; }

int Input::SetPortCount(int ports) {
  int i;

  if (s_started == 0 || ports > INPUT_PORTS) {
    return 0;
  }
  s_portCount = ports;
  for (i = ports; i < INPUT_PORTS; i++) {
    InputEvents::s_digitalHeld[i] = 0;
    InputEvents::s_analogHeld[i] = 0;
  }
  return 1;
}

void InputEvents::ReleaseAll(void *portHandlers, void *context) {
  InputHandler *handlers = (InputHandler *)portHandlers;
  int i;

  for (i = 0; i < Input::s_portCount; i++) {
    if ((s_pollMask >> i) & 1) {
      switch (Input::s_pads.type[i]) {
      case INPUT_TYPE_DIGITAL:
        if (Input::s_modes & INPUT_MODE_DIGITAL) {
          ReleaseDigital(i, &handlers[i], context);
        }
        s_digitalHeld[i] = 0;
        break;
      case INPUT_TYPE_ANALOG:
        if (Input::s_modes & INPUT_MODE_ANALOG) {
          ReleaseAnalog(i, &handlers[i], context);
        }
        s_analogHeld[i] = 0;
        break;
      }
    }
  }
}
