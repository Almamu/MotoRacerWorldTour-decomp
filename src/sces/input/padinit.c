/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): starting the pads (the game's
 * InputStart, without the memory cards). GCC 2.8.1, as the Makefile says. */

#include "input.h"
#include <libpad.h>

/* Starts the pads with ports in use (multitap must be 0): their buffers,
 * actuators and communication, and the analog sticks' defaults. */
int InputStart(int multitap, int ports) {
  int i;
  int portCount;
  if (multitap != 0) {
    return 0;
  }
  PadInitDirect((unsigned char *)&gInputBufs[0],
                (unsigned char *)&gInputBufs[1]);
  gInputPorts = gInputDefaultPorts;
  /* a variable: the loop's bound is a register */
  portCount = INPUT_PORTS;
  for (i = 0; i < portCount; i++) {
    PadSetAct(gInputPorts.port[i], gInputMotors[i].motor,
              sizeof(gInputMotors[i].motor));
  }
  InputStartCom();
  gInputPortCount = ports;
  gInputPortBufs = gInputBufs;
  gInputStartMultitap = multitap;
  gInputStarted = 1;
  InputSetAnalogCentre(INPUT_DEFAULT_CENTRE, INPUT_DEFAULT_CENTRE,
                       INPUT_DEFAULT_CENTRE, INPUT_DEFAULT_CENTRE);
  InputSetDeadZone(INPUT_DEFAULT_DEAD_ZONE, INPUT_DEFAULT_DEAD_ZONE,
                   INPUT_DEFAULT_DEAD_ZONE, INPUT_DEFAULT_DEAD_ZONE);
  InputSetAnalogScale(INPUT_DEFAULT_SCALE, INPUT_DEFAULT_SCALE,
                      INPUT_DEFAULT_SCALE, INPUT_DEFAULT_SCALE);
  return ports <= INPUT_PORTS;
}
