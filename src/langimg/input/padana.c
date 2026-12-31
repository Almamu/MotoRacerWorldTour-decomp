/* The game's pad layer (its second object, src/langimg/input/): the analog
 * sticks: the buttons and the four axes, centred, past the dead zone and
 * scaled, and the digital buttons' presses and releases to a handler's
 * callbacks. GCC 2.91.66 (docs/source_files.md, "The pad layer"). */

#include "input.h"

/* The second object's data, defined in its first module as the original laid
 * it out: .data (0x800C3C64-0x800C3C80, after libcard's), then .bss
 * (0x800DE398-0x800DE420, after libcard's; GCC writes the uninitialized ones
 * in the order they're first declared, input.h's). A word nothing reads is a
 * variable of its own. */
int gInputReady = 0;
unsigned short gInputDigitalHeld[INPUT_PORTS] = {0, 0};
unsigned short gInputAnalogHeld[INPUT_PORTS] = {0, 0};
unsigned char gInputPollMask = 0xFF; /* both ports, and the rest */
int gInputModes = 0xFFFF;            /* every type */
InputHandler *gInputHandlers = 0;
int gInputRumbleModes = INPUT_RUMBLE_ACTUATORS | INPUT_RUMBLE_ANALOG;

int gInputDeadZone[INPUT_PORTS][INPUT_AXES];
int gInputScale[INPUT_PORTS][INPUT_AXES];
InputAnalog gInputAnalogState;
int gInputAnalogExtra; /* unread */
int gInputCentre[INPUT_PORTS][INPUT_AXES];
InputPads *gInputLastPads;
void *gInputContext;
unsigned short gInputButtonsRead;
unsigned short gInputButtonsExtra[3]; /* unread */

InputAnalog *InputReadAnalog(int port) {
  PadBuf *buf;
  unsigned char *data;
  int position;

  buf = InputPortBuf(port);
  if (buf != 0) {
    if ((buf->type >> INPUT_TYPE_SHIFT) != INPUT_TYPE_ANALOG) {
      return 0;
    }
    port &= 0xF;
    data = buf->data.bytes;
    gInputAnalogState.buttons = ~buf->data.buttons;

    position = data[INPUT_DATA_LEFT_X] - gInputCentre[port][INPUT_AXIS_LEFT_X];
    if (position < -gInputDeadZone[port][INPUT_AXIS_LEFT_X]) {
      position += gInputDeadZone[port][INPUT_AXIS_LEFT_X];
    } else if (gInputDeadZone[port][INPUT_AXIS_LEFT_X] < position) {
      position -= gInputDeadZone[port][INPUT_AXIS_LEFT_X];
    } else {
      position = 0;
    }
    gInputAnalogState.leftX =
        (position << 8) / gInputScale[port][INPUT_AXIS_LEFT_X];

    position = data[INPUT_DATA_LEFT_Y] - gInputCentre[port][INPUT_AXIS_LEFT_Y];
    if (position < -gInputDeadZone[port][INPUT_AXIS_LEFT_Y]) {
      position += gInputDeadZone[port][INPUT_AXIS_LEFT_Y];
    } else if (gInputDeadZone[port][INPUT_AXIS_LEFT_Y] < position) {
      position -= gInputDeadZone[port][INPUT_AXIS_LEFT_Y];
    } else {
      position = 0;
    }
    gInputAnalogState.leftY =
        (position << 8) / gInputScale[port][INPUT_AXIS_LEFT_Y];

    position =
        data[INPUT_DATA_RIGHT_X] - gInputCentre[port][INPUT_AXIS_RIGHT_X];
    if (position < -gInputDeadZone[port][INPUT_AXIS_RIGHT_X]) {
      position += gInputDeadZone[port][INPUT_AXIS_RIGHT_X];
    } else if (gInputDeadZone[port][INPUT_AXIS_RIGHT_X] < position) {
      position -= gInputDeadZone[port][INPUT_AXIS_RIGHT_X];
    } else {
      position = 0;
    }
    gInputAnalogState.rightX =
        (position << 8) / gInputScale[port][INPUT_AXIS_RIGHT_X];

    position =
        data[INPUT_DATA_RIGHT_Y] - gInputCentre[port][INPUT_AXIS_RIGHT_Y];
    if (position < -gInputDeadZone[port][INPUT_AXIS_RIGHT_Y]) {
      position += gInputDeadZone[port][INPUT_AXIS_RIGHT_Y];
    } else if (gInputDeadZone[port][INPUT_AXIS_RIGHT_Y] < position) {
      position -= gInputDeadZone[port][INPUT_AXIS_RIGHT_Y];
    } else {
      position = 0;
    }
    gInputAnalogState.rightY =
        (position << 8) / gInputScale[port][INPUT_AXIS_RIGHT_Y];
    return &gInputAnalogState;
  }
  return 0;
}

int InputDigitalEvents(int port, InputHandler *handler, void *context,
                       int test) {
  Ev event;
  int handled;
  unsigned int i;
  InputCallback *callbacks;
  unsigned short previous;
  unsigned short held;
  unsigned short *buttons;

  handled = 0;
  previous = gInputDigitalHeld[port];
  buttons = InputButtons(port, 1);
  held = *buttons;
  port &= 0xF;
  event.port = port;
  event.held = held;
  event.pressed = held & (previous ^ held);
  event.released = previous & (previous ^ held);
  event.heldBefore = previous;
  if (buttons != 0) {
    if (!test) {
      callbacks = handler->digital;
      if (handler->digital[INPUT_DIGITAL_KEYS - 1] != 0) {
        handler->digital[INPUT_DIGITAL_KEYS - 1](&event, context,
                                                 handler->user);
      }
    }
    for (i = 0; i < INPUT_DIGITAL_KEYS; i++) {
      if (!test) {
        if (callbacks[i] != 0) {
          if (held & gInputButtonBits[i]) {
            if (previous & gInputButtonBits[i]) {
              event.value = INPUT_HELD;
              callbacks[i](&event, context, handler->user);
              handled = 1;
              if (gInputStopAtFirst) {
                break;
              }
            } else {
              gInputDigitalHeld[port] |= gInputButtonBits[i];
              event.value = INPUT_PRESSED;
              callbacks[i](&event, context, handler->user);
              handled = 1;
              if (gInputStopAtFirst) {
                break;
              }
            }
          } else if (previous & gInputButtonBits[i]) {
            gInputDigitalHeld[port] &= ~gInputButtonBits[i];
            event.value = INPUT_RELEASED;
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (gInputStopAtFirst) {
              break;
            }
          }
        } else {
          gInputDigitalHeld[port] |= held & gInputButtonBits[i];
        }
      } else if (held & gInputButtonBits[i]) {
        handled = 1;
      }
    }
  } else {
    gInputLastPads = InputCheckPort(port);
  }
  return handled;
}
