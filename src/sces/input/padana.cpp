/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the analog sticks: the buttons and
 * the four axes, centred, past the dead zone and scaled (the game's
 * InputSticks::Read).  GCC 2.8.1, as the Makefile says. */

#include "input.h"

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
