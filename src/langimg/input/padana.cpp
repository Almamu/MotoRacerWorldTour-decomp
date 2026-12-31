/* The game's pad layer (its second object, src/langimg/input/): the analog
 * sticks: the buttons and the four axes, centred, past the dead zone and
 * scaled, and the digital buttons' presses and releases to a handler's
 * callbacks. GCC 2.91.66 (docs/source_files.md, "The pad layer"). */

#include "input.h"

/* The second object's data, defined in its first module as the original laid
 * it out: .data (0x800C3C64-0x800C3C80, after libcard's), then .bss
 * (0x800DE398-0x800DE418, after libcard's; cc1plus writes the uninitialized
 * ones in the reverse of the order input.h declares them), then
 * InputButtons' (padtypes.cpp). */
int Input::s_ready = 0;
unsigned short InputEvents::s_digitalHeld[INPUT_PORTS] = {0, 0};
unsigned short InputEvents::s_analogHeld[INPUT_PORTS] = {0, 0};
unsigned char InputEvents::s_pollMask = 0xFF; /* both ports, and the rest */
int Input::s_modes = 0xFFFF;                  /* every type */
InputHandler *InputEvents::s_handlers = 0;
int InputRumble::s_modes = INPUT_RUMBLE_ACTUATORS | INPUT_RUMBLE_ANALOG;

int InputSticks::s_deadZone[INPUT_PORTS][INPUT_AXES];
int InputSticks::s_scale[INPUT_PORTS][INPUT_AXES];
InputAnalog InputSticks::s_state;
int InputSticks::s_stateSpare; /* unread */
int InputSticks::s_centre[INPUT_PORTS][INPUT_AXES];
InputPads *InputEvents::s_lastPads;
void *InputEvents::s_context;

InputAnalog *InputSticks::Read(int port) {
  PadBuf *buf;
  unsigned char *data;
  int position;

  buf = Input::PortBuffer(port);
  if (buf != 0) {
    if ((buf->type >> INPUT_TYPE_SHIFT) != INPUT_TYPE_ANALOG) {
      return 0;
    }
    port &= 0xF;
    data = buf->data.bytes;
    s_state.buttons = ~buf->data.buttons;

    position = data[INPUT_DATA_LEFT_X] - s_centre[port][INPUT_AXIS_LEFT_X];
    if (position < -s_deadZone[port][INPUT_AXIS_LEFT_X]) {
      position += s_deadZone[port][INPUT_AXIS_LEFT_X];
    } else if (s_deadZone[port][INPUT_AXIS_LEFT_X] < position) {
      position -= s_deadZone[port][INPUT_AXIS_LEFT_X];
    } else {
      position = 0;
    }
    s_state.leftX = (position << 8) / s_scale[port][INPUT_AXIS_LEFT_X];

    position = data[INPUT_DATA_LEFT_Y] - s_centre[port][INPUT_AXIS_LEFT_Y];
    if (position < -s_deadZone[port][INPUT_AXIS_LEFT_Y]) {
      position += s_deadZone[port][INPUT_AXIS_LEFT_Y];
    } else if (s_deadZone[port][INPUT_AXIS_LEFT_Y] < position) {
      position -= s_deadZone[port][INPUT_AXIS_LEFT_Y];
    } else {
      position = 0;
    }
    s_state.leftY = (position << 8) / s_scale[port][INPUT_AXIS_LEFT_Y];

    position = data[INPUT_DATA_RIGHT_X] - s_centre[port][INPUT_AXIS_RIGHT_X];
    if (position < -s_deadZone[port][INPUT_AXIS_RIGHT_X]) {
      position += s_deadZone[port][INPUT_AXIS_RIGHT_X];
    } else if (s_deadZone[port][INPUT_AXIS_RIGHT_X] < position) {
      position -= s_deadZone[port][INPUT_AXIS_RIGHT_X];
    } else {
      position = 0;
    }
    s_state.rightX = (position << 8) / s_scale[port][INPUT_AXIS_RIGHT_X];

    position = data[INPUT_DATA_RIGHT_Y] - s_centre[port][INPUT_AXIS_RIGHT_Y];
    if (position < -s_deadZone[port][INPUT_AXIS_RIGHT_Y]) {
      position += s_deadZone[port][INPUT_AXIS_RIGHT_Y];
    } else if (s_deadZone[port][INPUT_AXIS_RIGHT_Y] < position) {
      position -= s_deadZone[port][INPUT_AXIS_RIGHT_Y];
    } else {
      position = 0;
    }
    s_state.rightY = (position << 8) / s_scale[port][INPUT_AXIS_RIGHT_Y];
    return &s_state;
  }
  return 0;
}

int InputEvents::Digital(int port, InputHandler *handler, void *context,
                         int test) {
  Ev event;
  int handled;
  unsigned int i;
  InputCallback *callbacks;
  unsigned short previous;
  unsigned short held;
  unsigned short *buttons;

  handled = 0;
  previous = s_digitalHeld[port];
  buttons = InputButtons::Read(port, 1);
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
          if (held & s_buttonBits[i]) {
            if (previous & s_buttonBits[i]) {
              event.value = INPUT_HELD;
              callbacks[i](&event, context, handler->user);
              handled = 1;
              if (s_stopAtFirst) {
                break;
              }
            } else {
              s_digitalHeld[port] |= s_buttonBits[i];
              event.value = INPUT_PRESSED;
              callbacks[i](&event, context, handler->user);
              handled = 1;
              if (s_stopAtFirst) {
                break;
              }
            }
          } else if (previous & s_buttonBits[i]) {
            s_digitalHeld[port] &= ~s_buttonBits[i];
            event.value = INPUT_RELEASED;
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (s_stopAtFirst) {
              break;
            }
          }
        } else {
          s_digitalHeld[port] |= held & s_buttonBits[i];
        }
      } else if (held & s_buttonBits[i]) {
        handled = 1;
      }
    }
  } else {
    s_lastPads = Input::CheckPort(port);
  }
  return handled;
}
