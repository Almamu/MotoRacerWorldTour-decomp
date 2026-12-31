/* The developers' pad layer, both executables' (one source: the boot
 * executable's GCC 2.8.1 and the game's 2.91.66 build it the same way): the
 * analog sticks' scale, centre and dead zone for every port. The start of the
 * game's second object (after libcard's END); in the boot executable after
 * InputButtons::ReadBoth (docs/source_files.md, "The pad layer"). */

#include "input.h"

int InputSticks::SetScale(int leftX, int leftY, int rightX, int rightY) {
  int i;
  for (i = 0; i < Input::s_portCount; i++) {
    s_scale[i][INPUT_AXIS_LEFT_X] = leftX;
    s_scale[i][INPUT_AXIS_LEFT_Y] = leftY;
    s_scale[i][INPUT_AXIS_RIGHT_X] = rightX;
    s_scale[i][INPUT_AXIS_RIGHT_Y] = rightY;
  }
  return 1;
}

int InputSticks::SetCentre(int leftX, int leftY, int rightX, int rightY) {
  int i;
  for (i = 0; i < Input::s_portCount; i++) {
    s_centre[i][INPUT_AXIS_LEFT_X] = leftX;
    s_centre[i][INPUT_AXIS_LEFT_Y] = leftY;
    s_centre[i][INPUT_AXIS_RIGHT_X] = rightX;
    s_centre[i][INPUT_AXIS_RIGHT_Y] = rightY;
  }
  return 1;
}

int InputSticks::SetDeadZone(int leftX, int leftY, int rightX, int rightY) {
  int i;
  for (i = 0; i < Input::s_portCount; i++) {
    s_deadZone[i][INPUT_AXIS_LEFT_X] = leftX;
    s_deadZone[i][INPUT_AXIS_LEFT_Y] = leftY;
    s_deadZone[i][INPUT_AXIS_RIGHT_X] = rightX;
    s_deadZone[i][INPUT_AXIS_RIGHT_Y] = rightY;
  }
  return 1;
}
