/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): starting the pads (the game's
 * Input::Start, without the memory cards). GCC 2.8.1, as the Makefile says. */

#include "input.h"
#include <libpad.h>

/* Starts the pads with ports in use (multitap must be 0): their buffers,
 * actuators and communication, and the analog sticks' defaults. */
int Input::Start(int multitap, int ports) {
  int i;
  int portCount;
  if (multitap != 0) {
    return 0;
  }
  PadInitDirect((unsigned char *)&s_bufs[0], (unsigned char *)&s_bufs[1]);
  s_ports = s_defaultPorts;
  /* a variable: the loop's bound is a register */
  portCount = INPUT_PORTS;
  for (i = 0; i < portCount; i++) {
    PadSetAct(s_ports.port[i], s_motors[i].motor, sizeof(s_motors[i].motor));
  }
  PadStartCom();
  s_portCount = ports;
  s_portBufs = s_bufs;
  s_multitap = multitap;
  s_started = 1;
  InputSticks::SetCentre(INPUT_DEFAULT_CENTRE, INPUT_DEFAULT_CENTRE,
                         INPUT_DEFAULT_CENTRE, INPUT_DEFAULT_CENTRE);
  InputSticks::SetDeadZone(INPUT_DEFAULT_DEAD_ZONE, INPUT_DEFAULT_DEAD_ZONE,
                           INPUT_DEFAULT_DEAD_ZONE, INPUT_DEFAULT_DEAD_ZONE);
  InputSticks::SetScale(INPUT_DEFAULT_SCALE, INPUT_DEFAULT_SCALE,
                        INPUT_DEFAULT_SCALE, INPUT_DEFAULT_SCALE);
  return ports <= INPUT_PORTS;
}
