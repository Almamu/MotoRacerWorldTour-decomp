/* The developers' pad layer, its first object (after libgte's PATCHGTE): the
 * controllers' modes, the ports found, and starting and stopping the pads and
 * the memory cards. GCC 2.91.66 (docs/source_files.md, "The pad layer"). */

#include "input.h"
#include <libapi.h>
#include <libcard.h>
#include <libetc.h>
#include <libpad.h>

/* Its data, as the original laid it out: .data (0x800C3BB0-0x800C3C54), then
 * .bss (0x800DE2F8-0x800DE378: uninitialized globals, which maspsx puts in
 * .bss in the order they're defined). Most of the tables are the second
 * object's (padana.c). A word nothing reads is a variable of its own. */
int gInputStarted = 0;
int gInputStartMultitap = 0;
int gInputStopAtFirst = 0;
/* the actuators' alignment: the first two bytes of a port's InputMotors to
 * its two motors, nothing to the rest */
unsigned char gInputActAlign[8] = {0x00, 0x01, 0xFF, 0xFF,
                                   0xFF, 0xFF, 0x00, 0x00};
int gInputButtonBits[INPUT_ANALOG_KEYS] = {
    INPUT_BUTTON_UP,     INPUT_BUTTON_DOWN,     INPUT_BUTTON_LEFT,
    INPUT_BUTTON_RIGHT,  INPUT_BUTTON_TRIANGLE, INPUT_BUTTON_CROSS,
    INPUT_BUTTON_SQUARE, INPUT_BUTTON_CIRCLE,   INPUT_BUTTON_L1,
    INPUT_BUTTON_L2,     INPUT_BUTTON_R1,       INPUT_BUTTON_R2,
    INPUT_BUTTON_START,  INPUT_BUTTON_SELECT,   INPUT_BUTTON_L3,
    INPUT_BUTTON_R3};
/* a multitap's slots: port 0's and port 1's four (nothing reads them) */
int gInputMultitapPorts[8] = {0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13};
InputPorts gInputDefaultPorts = {{0x00, 0x10}};
int gInputPortSpare[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; /* unread */
int gInputPortModes[INPUT_PORTS] = {-1, -1};
int gInputMainModes[INPUT_PORTS] = {-1, -1};

PadBuf gInputBufs[INPUT_PORTS];
PadBuf *gInputPortBufs;
InputPads gInputPads;
InputMotors gInputMotors[INPUT_PORTS];
int gInputMotorsExtra; /* unread */
InputPorts gInputPorts;
int gInputPortCount;
int gInputPortCountExtra; /* unread */
InputPads gInputToldTypes;

int InputPortMode(int port) {
  return PadInfoMode(gInputPorts.port[port], InfoModeCurExOffs, 0);
}

/* Sets a port's main mode (analog or not), trying again every
 * INPUT_MAIN_MODE_WAIT frames; the controller's extended ID (0: no modes),
 * or -1 when it didn't take. */
int InputSetMainMode(int port, int mode) {
  int triesLeft = INPUT_MAIN_MODE_TRIES;
  int result = PadInfoMode(gInputPorts.port[port], InfoModeCurExID, 0);
  if (result != 0) {
    while (PadSetMainMode(gInputPorts.port[port], mode, 0) == 0) {
      VSync(INPUT_MAIN_MODE_WAIT);
      if (--triesLeft < 0) {
        result = -1;
        break;
      }
    }
  }
  return result;
}

InputPads *InputFindPads(void) {
  int i;
  if (gInputStarted == 0) {
    return 0;
  }
  gInputPads.count = 0;
  for (i = 0; i < INPUT_PORTS; i++) {
    gInputPads.type[i] = INPUT_TYPE_NONE;
    gInputToldTypes.type[i] = INPUT_TYPE_NONE;
  }
  if (gInputBufs[0].status == 0) {
    gInputPads.count++;
    gInputPads.type[0] = gInputBufs[0].type >> INPUT_TYPE_SHIFT;
  }
  if (gInputBufs[1].status == 0) {
    gInputPads.count++;
    gInputPads.type[1] = gInputBufs[1].type >> INPUT_TYPE_SHIFT;
  }
  return &gInputPads;
}

InputPads *InputCheckPort(int port) {
  InputPads *pads;
  signed char *types;
  PadBuf *bufs;

  if (gInputStarted == 0) {
    return 0;
  }
  pads = &gInputPads;
  types = pads->type;
  bufs = gInputBufs;
  types[port] = INPUT_TYPE_NONE;
  if (bufs[port].status == 0) {
    types[port] = bufs[port].type >> INPUT_TYPE_SHIFT;
  }
  return pads;
}

int InputCountPads(void) {
  if (gInputStarted == 0) {
    return 0;
  }
  gInputPads.count = 0;
  if (gInputBufs[0].status == 0) {
    gInputPads.count = 1;
  }
  if (gInputBufs[1].status == 0) {
    gInputPads.count++;
  }
  return gInputPads.count;
}

/* A port's buffer, if a controller answered there. */
PadBuf *InputPortBuf(int port) {
  if (gInputStarted == 0) {
    return 0;
  }
  if (port > gInputPortCount - 1 || port < 0) {
    return 0;
  }
  if (gInputPortBufs[port].status == 0) {
    return &gInputPortBufs[port];
  }
  return 0;
}

int InputStart(int multitap, int ports) {
  int i;
  if (multitap != 0) {
    return 0;
  }
  EnterCriticalSection();
  InitCARD(0);
  ExitCriticalSection();
  StartCARD();
  _bu_init();
  PadInitDirect((unsigned char *)&gInputBufs[0],
                (unsigned char *)&gInputBufs[1]);
  gInputPorts = gInputDefaultPorts;
  for (i = 0; i < INPUT_PORTS; i++) {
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

int InputInit(int multitap, int ports) {
  if (InputStart(multitap, ports) == 0) {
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
