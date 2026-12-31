/* The game's pad layer (its second object, src/langimg/input/): the ports'
 * controller types checked again, and a port's buttons.
 * GCC 2.91.66 (docs/source_files.md, "The pad layer"). */

#include "input.h"

int InputNoneHeld(void) {
  int i;
  int anyHeld;

  anyHeld = 0;
  if (gInputReady == 0) {
    return 0;
  }
  for (i = 0; i < gInputPortCount; i++) {
    if ((gInputPollMask >> i) & 1) {
      switch (gInputPads.type[i]) {
      case INPUT_TYPE_DIGITAL:
        if (gInputModes & INPUT_MODE_DIGITAL) {
          if (InputDigitalEvents(i, 0, 0, 1)) {
            anyHeld = 1;
          }
        }
        break;
      case INPUT_TYPE_ANALOG:
        if (gInputModes & INPUT_MODE_ANALOG) {
          if (InputAnalogEvents(i, 0, 0, 1)) {
            anyHeld = 1;
          }
        }
        break;
      default:
        gInputLastPads = InputCheckPort(i);
        break;
      }
    }
  }
  return anyHeld ^ 1;
}

unsigned short *InputButtons(int port, int digital) {
  PadBuf *buf;
  int type;
  int flags;
  int taken;
  int high;
  int low;

  buf = InputPortBuf(port);
  if (buf == 0) {
    return 0;
  }
  type = buf->type >> INPUT_TYPE_SHIFT;
  flags = gInputModes;
  if (digital) {
    if (type != INPUT_TYPE_DIGITAL) {
      return 0;
    }
    taken = flags & INPUT_MODE_DIGITAL;
  } else if (type == INPUT_TYPE_DIGITAL &&
             (taken = flags & INPUT_MODE_DIGITAL)) {
  } else if (type == INPUT_TYPE_JOYSTICK &&
             (taken = flags & INPUT_MODE_JOYSTICK)) {
  } else if (type != INPUT_TYPE_ANALOG) {
    return 0;
  } else {
    taken = flags & INPUT_MODE_ANALOG;
  }
  if (!taken) {
    return 0;
  }
  high = buf->data.bytes[1] << 8;
  low = buf->data.bytes[0];
  gInputButtonsRead = ~(high | low);
  return &gInputButtonsRead;
}
