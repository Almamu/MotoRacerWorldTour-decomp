/* The game's pad layer (its second object, src/langimg/input/): which
 * controllers vibrate, and setting their motors. GCC 2.91.66
 * (docs/source_files.md, "The pad layer"). */

#include "input.h"
#include <libpad.h>

void InputRumble::SetModes(int flags) { s_modes = flags; }

int InputRumble::Can(int port) {
  PadBuf *bufs;
  PadBuf *buf;
  int handled;

  bufs = Input::s_bufs;
  buf = &bufs[port];

  handled = 0;
  if (buf->status == 0) {
    if (PadInfoMode(Input::s_ports.port[port], InfoModeCurExID, 0) != 0) {
      handled = s_modes & INPUT_RUMBLE_ACTUATORS;
    } else if ((buf->type >> INPUT_TYPE_SHIFT) == INPUT_TYPE_ANALOG) {
      if (s_modes & INPUT_RUMBLE_ANALOG) {
        handled = 1;
      }
    }
  }
  return handled;
}

int InputRumble::Set(int port, int level) {
  PadBuf *bufs;
  PadBuf *buf;

  if (Input::s_started == 0) {
    return 0;
  }
  bufs = Input::s_bufs;
  buf = &bufs[port];
  if (buf->status != 0) {
    return 0;
  }
  if (PadInfoMode(Input::s_ports.port[port], InfoModeCurExID, 0) != 0) {
    if (s_modes & INPUT_RUMBLE_ACTUATORS) {
      Input::s_motors[port].both = level;
    }
    return 1;
  }
  if ((buf->type >> INPUT_TYPE_SHIFT) == INPUT_TYPE_ANALOG) {
    if (s_modes & INPUT_RUMBLE_ANALOG) {
      /* the analog pad's motors: its first 0x40, its second on or off */
      Input::s_motors[port].both = ((level & 1) << 8) | 0x40;
    }
    return 1;
  }
  Input::s_motors[port].both = 0;
  return 0;
}
