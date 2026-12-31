/* The developers' pad layer, its first object (after libgte's PATCHGTE): the
 * controllers' modes, the ports found, and starting and stopping the pads and
 * the memory cards. Not Sony's code; GCC 2.91.66 (docs/source_files.md). */

#include "input.h"
#include <libapi.h>
#include <libcard.h>
#include <libetc.h>
#include <libpad.h>

/* Its data, as the original laid it out: .data (0x800C3BB0-0x800C3C54), then
 * .bss (0x800DE2F8-0x800DE378: uninitialized globals, which maspsx puts in
 * .bss in the order they're defined). Most of the tables are the second
 * object's (pad2.h). A word nothing reads is a variable of its own. */
int gInputStarted = 0;     /* started */
int gInputStartArg = 0;    /* InputStart's argument, kept */
int gInputStopAtFirst = 0; /* stop at the first callback */
unsigned char gInputActAlign[8] = {
    0x00, 0x01, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00}; /* the actuators' alignment */
int gInputButtonBits[16] = {0x10,   0x40,   0x80,  0x20,  0x1000, 0x4000,
                            0x8000, 0x2000, 0x400, 0x100, 0x800,  0x200,
                            0x8,    0x1,    0x2,   0x4}; /* each button's bit */
int gInputSlots[8] = {
    0,    1,    2,   3, 0x10,
    0x11, 0x12, 0x13}; /* the multitap's slots' ports (nothing reads them) */
PadPorts gInputPortNumbers = {{0x00, 0x10}}; /* the ports' numbers */
int gInputPortSpare[6] = {0xFF, 0xFF, 0xFF,
                          0xFF, 0xFF, 0xFF}; /* nothing reads it */
int gInputPortModes[2] = {-1, -1};           /* each port's mode */
int gInputMainModes[2] = {-1, -1}; /* each port's main mode to set, or -1 */

extern int gInputReady;

PadBuf gInputBufs[2];
PadBuf *gInputBufPtr;
PadTypes gInputPads;    /* with the ports' state after it, pad2.h's PadSys */
int gInputPadsExtra[2]; /* nothing reads it */
unsigned char gInputMotors[2][2]; /* each port's motors */
int gInputMotorsExtra;            /* nothing reads it */
PadPorts gInputPorts;
int gInputPortCount;         /* ports in use */
int gInputPortCountExtra;    /* nothing reads it */
PadTypes gInputToldTypes;    /* the types the handlers were last told */
int gInputToldTypesExtra[2]; /* nothing reads it */

extern PadTypes *gInputLastPads;

void InputStartCom(void);
void InputStopCom(void);
int InputSetAnalogScale(int a, int b, int c, int d);
int InputSetAnalogCentre(int a, int b, int c, int d);
int InputSetDeadZone(int a, int b, int c, int d);

int InputPortMode(int p) {
  return PadInfoMode(gInputPorts.port[p], InfoModeCurExOffs, 0);
}

/* Sets port p's main mode (analog or not), retrying for 100 frames. */
int InputSetMainMode(int p, int mode) {
  int n = 100;
  int r = PadInfoMode(gInputPorts.port[p], InfoModeCurExID, 0);
  if (r != 0) {
    while (PadSetMainMode(gInputPorts.port[p], mode, 0) == 0) {
      VSync(10);
      if (--n < 0) {
        r = -1;
        break;
      }
    }
  }
  return r;
}

PadTypes *InputFindPads(void) {
  int i;
  if (gInputStarted == 0) {
    return 0;
  }
  gInputPads.n = 0;
  for (i = 0; i < 2; i++) {
    gInputPads.type[i] = 0;
    gInputToldTypes.type[i] = 0;
  }
  if (gInputBufs[0].status == 0) {
    gInputPads.n++;
    gInputPads.type[0] = gInputBufs[0].type >> 4;
  }
  if (gInputBufs[1].status == 0) {
    gInputPads.n++;
    gInputPads.type[1] = gInputBufs[1].type >> 4;
  }
  return &gInputPads;
}

PadTypes *InputCheckPort(int p) {
  PadTypes *t;
  char *type;
  PadBuf *buf;

  if (gInputStarted == 0) {
    return 0;
  }
  t = &gInputPads;
  type = t->type;
  buf = gInputBufs;
  type[p] = 0;
  if (buf[p].status == 0) {
    type[p] = buf[p].type >> 4;
  }
  return t;
}

int InputCountPads(void) {
  if (gInputStarted == 0) {
    return 0;
  }
  gInputPads.n = 0;
  if (gInputBufs[0].status == 0) {
    gInputPads.n = 1;
  }
  if (gInputBufs[1].status == 0) {
    gInputPads.n++;
  }
  return gInputPads.n;
}

/* Port p's buffer, if a controller answered there. */
PadBuf *InputPortBuf(int p) {
  if (gInputStarted == 0) {
    return 0;
  }
  if (p > gInputPortCount - 1 || p < 0) {
    return 0;
  }
  if (gInputBufPtr[p].status == 0) {
    return &gInputBufPtr[p];
  }
  return 0;
}

int InputStart(int a, int n) {
  int i;
  if (a != 0) {
    return 0;
  }
  EnterCriticalSection();
  InitCARD(0);
  ExitCriticalSection();
  StartCARD();
  _bu_init();
  PadInitDirect((unsigned char *)&gInputBufs[0],
                (unsigned char *)&gInputBufs[1]);
  gInputPorts = gInputPortNumbers;
  for (i = 0; i < 2; i++) {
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

int InputInit(int a, int n) {
  if (InputStart(a, n) == 0) {
    return 0;
  }
  gInputLastPads = InputFindPads();
  gInputReady = 1;
  return 1;
}

int InputStop(void) {
  if (gInputStarted == 0) {
    return 0;
  }
  StopCARD();
  InputStopCom();
  gInputStarted = 0;
  return 1;
}
