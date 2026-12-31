/* The game's pad layer (its second object, src/langimg/input/): which
 * controllers vibrate, and setting their motors. GCC 2.91.66
 * (docs/source_files.md, "The pad layer"). */

#include "input.h"
#include <libpad.h>

void InputSetRumbleModes(int flags) { gInputRumbleModes = flags; }

int InputCanRumble(int port) {
  PadBuf *bufs;
  PadBuf *buf;
  int handled;

  bufs = gInputBufs;
  buf = &bufs[port];

  handled = 0;
  if (buf->status == 0) {
    if (PadInfoMode(gInputPorts.port[port], InfoModeCurExID, 0) != 0) {
      handled = gInputRumbleModes & INPUT_RUMBLE_ACTUATORS;
    } else if ((buf->type >> INPUT_TYPE_SHIFT) == INPUT_TYPE_ANALOG) {
      if (gInputRumbleModes & INPUT_RUMBLE_ANALOG) {
        handled = 1;
      }
    }
  }
  return handled;
}

int InputRumble(int port, int level) {
  PadBuf *bufs;
  PadBuf *buf;

  if (gInputStarted == 0) {
    return 0;
  }
  bufs = gInputBufs;
  buf = &bufs[port];
  if (buf->status != 0) {
    return 0;
  }
  if (PadInfoMode(gInputPorts.port[port], InfoModeCurExID, 0) != 0) {
    if (gInputRumbleModes & INPUT_RUMBLE_ACTUATORS) {
      gInputMotors[port].both = level;
    }
    return 1;
  }
  if ((buf->type >> INPUT_TYPE_SHIFT) == INPUT_TYPE_ANALOG) {
    if (gInputRumbleModes & INPUT_RUMBLE_ANALOG) {
      /* the analog pad's motors: its first 0x40, its second on or off */
      gInputMotors[port].both = ((level & 1) << 8) | 0x40;
    }
    return 1;
  }
  gInputMotors[port].both = 0;
  return 0;
}
