/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): port p's buttons, if its
 * controller's type is one the modes taken allow (the game's InputButtons), and
 * both ports' together.  GCC 2.8.1, as the Makefile says. */

#include "input.h"

/* Port p's buttons (a pressed one's bit set), or 0; with digital set, only a
 * digital controller's. */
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
    if (type == INPUT_TYPE_DIGITAL) {
      taken = flags & INPUT_MODE_DIGITAL;
    } else {
      return 0;
    }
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

/* Both ports' buttons: port 1's in the high half, port 0's in the low. */
int InputBothButtons(void) {
  unsigned short *buttons;
  int bits;

  buttons = InputButtons(1, 0);
  bits = 0;
  if (buttons != 0) {
    bits = *buttons;
  }
  bits <<= 16;
  buttons = InputButtons(0, 0);
  if (buttons != 0) {
    bits |= *buttons;
  }
  return bits;
}
