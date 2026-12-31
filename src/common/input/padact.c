/* The developers' pad layer, both executables' (one source: the boot
 * executable's GCC 2.8.1 and the game's 2.91.66 build it the same way): the
 * analog sticks' scale, centre and dead zone for every port. The start of the
 * game's second object (after libcard's END); in the boot executable after
 * InputBothButtons (docs/source_files.md, "The pad layer"). */

#include "input.h"

int InputSetAnalogScale(int leftX, int leftY, int rightX, int rightY) {
  int i;
  for (i = 0; i < gInputPortCount; i++) {
    gInputScale[i][INPUT_AXIS_LEFT_X] = leftX;
    gInputScale[i][INPUT_AXIS_LEFT_Y] = leftY;
    gInputScale[i][INPUT_AXIS_RIGHT_X] = rightX;
    gInputScale[i][INPUT_AXIS_RIGHT_Y] = rightY;
  }
  return 1;
}

int InputSetAnalogCentre(int leftX, int leftY, int rightX, int rightY) {
  int i;
  for (i = 0; i < gInputPortCount; i++) {
    gInputCentre[i][INPUT_AXIS_LEFT_X] = leftX;
    gInputCentre[i][INPUT_AXIS_LEFT_Y] = leftY;
    gInputCentre[i][INPUT_AXIS_RIGHT_X] = rightX;
    gInputCentre[i][INPUT_AXIS_RIGHT_Y] = rightY;
  }
  return 1;
}

int InputSetDeadZone(int leftX, int leftY, int rightX, int rightY) {
  int i;
  for (i = 0; i < gInputPortCount; i++) {
    gInputDeadZone[i][INPUT_AXIS_LEFT_X] = leftX;
    gInputDeadZone[i][INPUT_AXIS_LEFT_Y] = leftY;
    gInputDeadZone[i][INPUT_AXIS_RIGHT_X] = rightX;
    gInputDeadZone[i][INPUT_AXIS_RIGHT_Y] = rightY;
  }
  return 1;
}
