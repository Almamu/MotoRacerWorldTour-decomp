/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md): starting the pads (the game's InputStart, without the
 * memory cards). Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"
#include <libpad.h>

extern int gInputStarted; /* started */
extern int gInputStartArg;
extern PadPorts gInputPortNumbers; /* the ports' numbers, 0x00 and 0x10 */
extern PadBuf gInputBufs[2];
extern PadBuf *gInputBufPtr;
extern unsigned char gInputMotors[2][2]; /* each port's motors */
extern PadPorts gInputPorts;
extern int gInputPortCount; /* ports in use */

void InputStartCom(void);
int InputSetAnalogScale(int a, int b, int c, int d);
int InputSetAnalogCentre(int a, int b, int c, int d);
int InputSetDeadZone(int a, int b, int c, int d);

/* Starts the pads with n ports in use (a must be 0): their buffers, actuators
 * and communication, and the analog sticks' defaults. */
int InputStart(int a, int n) {
  int i;
  int ports;
  if (a != 0) {
    return 0;
  }
  PadInitDirect((unsigned char *)&gInputBufs[0],
                (unsigned char *)&gInputBufs[1]);
  gInputPorts = gInputPortNumbers;
  /* a variable: the loop's bound is a register */
  ports = 2;
  for (i = 0; i < ports; i++) {
    PadSetAct(gInputPorts.port[i], gInputMotors[i], 2);
  }
  InputStartCom();
  gInputPortCount = n;
  gInputBufPtr = gInputBufs;
  gInputStartArg = a;
  gInputStarted = 1;
  InputSetAnalogCentre(0x80, 0x80, 0x80, 0x80);
  InputSetDeadZone(0x1E, 0x1E, 0x1E, 0x1E);
  InputSetAnalogScale(0x100, 0x100, 0x100, 0x100);
  return n < 3;
}
