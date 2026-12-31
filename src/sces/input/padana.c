/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the analog sticks: the buttons and
 * the four axes, centred, past the dead zone and scaled (the game's
 * InputReadAnalog).  GCC 2.8.1, as the Makefile says. */

#include "input.h"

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
