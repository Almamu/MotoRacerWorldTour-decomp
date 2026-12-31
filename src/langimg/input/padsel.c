/* The game's pad layer (its second object, src/langimg/input/): the analog
 * buttons all released to a handler, the mode mask, the number of ports, and
 * switching from one handler to another. GCC 2.91.66
 * (docs/source_files.md, "The pad layer"). */

#include "input.h"

void InputAnalogRelease(int port, InputHandler *handler, void *context) {
  Ev event;
  unsigned int i;
  unsigned short previous;

  i = 0;
  port &= 0xF;
  previous = gInputAnalogHeld[port];
  event.held = 0;
  event.pressed = 0;
  event.released = previous;
  event.heldBefore = previous;
  do {
    if (handler->analog[i] != 0 &&
        (gInputAnalogHeld[port] & gInputButtonBits[i])) {
      event.value = INPUT_RELEASED;
      gInputAnalogHeld[port] &= ~gInputButtonBits[i];
      handler->analog[i](&event, context, handler->user);
    }
    i++;
    /* one past the analog callbacks: the first axis', whose button (past
     * gInputButtonBits, a multitap port's 0) is never held */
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

void InputSetModes(int flags) { gInputModes = flags; }

int InputSetPortCount(int ports) {
  int i;

  if (gInputStarted == 0 || ports > INPUT_PORTS) {
    return 0;
  }
  gInputPortCount = ports;
  for (i = ports; i < INPUT_PORTS; i++) {
    gInputDigitalHeld[i] = 0;
    gInputAnalogHeld[i] = 0;
  }
  return 1;
}

void InputReleaseAll(void *portHandlers, void *context) {
  InputHandler *handlers = portHandlers;
  int i;

  for (i = 0; i < gInputPortCount; i++) {
    if ((gInputPollMask >> i) & 1) {
      switch (gInputPads.type[i]) {
      case INPUT_TYPE_DIGITAL:
        if (gInputModes & INPUT_MODE_DIGITAL) {
          InputDigitalRelease(i, &handlers[i], context);
        }
        gInputDigitalHeld[i] = 0;
        break;
      case INPUT_TYPE_ANALOG:
        if (gInputModes & INPUT_MODE_ANALOG) {
          InputAnalogRelease(i, &handlers[i], context);
        }
        gInputAnalogHeld[i] = 0;
        break;
      }
    }
  }
}
