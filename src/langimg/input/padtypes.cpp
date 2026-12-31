/* The game's pad layer (its second object, src/langimg/input/): the ports'
 * controller types checked again, and a port's buttons.
 * GCC 2.91.66 (docs/source_files.md, "The pad layer"). */

#include "input.h"

/* The second object's last .bss (0x800DE418-0x800DE420), after padana's:
 * Read's result and two words nothing reads. */
unsigned short InputButtons::s_buttons;
unsigned short InputButtons::s_spare;
int InputButtons::s_spareWord;

int InputEvents::NoneHeld(void) {
  int i;
  int anyHeld;

  anyHeld = 0;
  if (Input::s_ready == 0) {
    return 0;
  }
  for (i = 0; i < Input::s_portCount; i++) {
    if ((s_pollMask >> i) & 1) {
      switch (Input::s_pads.type[i]) {
      case INPUT_TYPE_DIGITAL:
        if (Input::s_modes & INPUT_MODE_DIGITAL) {
          if (Digital(i, 0, 0, 1)) {
            anyHeld = 1;
          }
        }
        break;
      case INPUT_TYPE_ANALOG:
        if (Input::s_modes & INPUT_MODE_ANALOG) {
          if (Analog(i, 0, 0, 1)) {
            anyHeld = 1;
          }
        }
        break;
      default:
        s_lastPads = Input::CheckPort(i);
        break;
      }
    }
  }
  return anyHeld ^ 1;
}

unsigned short *InputButtons::Read(int port, int digital) {
  PadBuf *buf;
  int type;
  int flags;
  int taken;
  int high;
  int low;

  buf = Input::PortBuffer(port);
  if (buf == 0) {
    return 0;
  }
  type = buf->type >> INPUT_TYPE_SHIFT;
  flags = Input::s_modes;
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
  s_buttons = ~(high | low);
  return &s_buttons;
}
