/* The developers' pad layer, its first object (after libgte's PATCHGTE): the
 * controllers' modes, the ports found, and starting and stopping the pads and
 * the memory cards. GCC 2.91.66 (docs/source_files.md, "The pad layer"). */

#include "input.h"
#include <libapi.h>
#include <libcard.h>
#include <libetc.h>
#include <libpad.h>

/* Its data, as the original laid it out: .data (0x800C3BB0-0x800C3C54), then
 * .bss (0x800DE2F8-0x800DE378: the uninitialized members, which cc1plus
 * writes in the reverse of the order input.h declares them). Most of the
 * tables are the second object's (padana.cpp). A word nothing reads is a
 * member of its own. */
int Input::s_started = 0;
int Input::s_multitap = 0;
int InputEvents::s_stopAtFirst = 0;
/* the actuators' alignment: the first two bytes of a port's InputMotors to
 * its two motors, nothing to the rest */
unsigned char InputRumble::s_actAlign[8] = {0x00, 0x01, 0xFF, 0xFF,
                                            0xFF, 0xFF, 0x00, 0x00};
int InputEvents::s_buttonBits[INPUT_ANALOG_KEYS] = {
    INPUT_BUTTON_UP,     INPUT_BUTTON_DOWN,     INPUT_BUTTON_LEFT,
    INPUT_BUTTON_RIGHT,  INPUT_BUTTON_TRIANGLE, INPUT_BUTTON_CROSS,
    INPUT_BUTTON_SQUARE, INPUT_BUTTON_CIRCLE,   INPUT_BUTTON_L1,
    INPUT_BUTTON_L2,     INPUT_BUTTON_R1,       INPUT_BUTTON_R2,
    INPUT_BUTTON_START,  INPUT_BUTTON_SELECT,   INPUT_BUTTON_L3,
    INPUT_BUTTON_R3};
/* a multitap's slots: port 0's and port 1's four (nothing reads them) */
int Input::s_multitapPorts[8] = {0x00, 0x01, 0x02, 0x03,
                                 0x10, 0x11, 0x12, 0x13};
InputPorts Input::s_defaultPorts = {{0x00, 0x10}};
int Input::s_portSpare[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; /* unread */
int Input::s_portModes[INPUT_PORTS] = {-1, -1};
int Input::s_mainModes[INPUT_PORTS] = {-1, -1};

PadBuf Input::s_bufs[INPUT_PORTS];
PadBuf *Input::s_portBufs;
InputPads Input::s_pads;
InputMotors Input::s_motors[INPUT_PORTS];
int Input::s_motorsSpare; /* unread */
InputPorts Input::s_ports;
int Input::s_portCount;
int Input::s_portCountSpare; /* unread */
InputPads Input::s_toldTypes;

int Input::PortMode(int port) {
  return PadInfoMode(s_ports.port[port], InfoModeCurExOffs, 0);
}

/* Sets a port's main mode (analog or not), trying again every
 * INPUT_MAIN_MODE_WAIT frames; the controller's extended ID (0: no modes),
 * or -1 when it didn't take. */
int Input::SetMainMode(int port, int mode) {
  int triesLeft = INPUT_MAIN_MODE_TRIES;
  int result = PadInfoMode(s_ports.port[port], InfoModeCurExID, 0);
  if (result != 0) {
    while (PadSetMainMode(s_ports.port[port], mode, 0) == 0) {
      VSync(INPUT_MAIN_MODE_WAIT);
      if (--triesLeft < 0) {
        result = -1;
        break;
      }
    }
  }
  return result;
}

InputPads *Input::FindPads(void) {
  int i;
  if (s_started == 0) {
    return 0;
  }
  s_pads.count = 0;
  for (i = 0; i < INPUT_PORTS; i++) {
    s_pads.type[i] = INPUT_TYPE_NONE;
    s_toldTypes.type[i] = INPUT_TYPE_NONE;
  }
  if (s_bufs[0].status == 0) {
    s_pads.count++;
    s_pads.type[0] = s_bufs[0].type >> INPUT_TYPE_SHIFT;
  }
  if (s_bufs[1].status == 0) {
    s_pads.count++;
    s_pads.type[1] = s_bufs[1].type >> INPUT_TYPE_SHIFT;
  }
  return &s_pads;
}

InputPads *Input::CheckPort(int port) {
  InputPads *pads;
  signed char *types;
  PadBuf *bufs;

  if (s_started == 0) {
    return 0;
  }
  pads = &s_pads;
  types = pads->type;
  bufs = s_bufs;
  types[port] = INPUT_TYPE_NONE;
  if (bufs[port].status == 0) {
    types[port] = bufs[port].type >> INPUT_TYPE_SHIFT;
  }
  return pads;
}

int Input::CountPads(void) {
  if (s_started == 0) {
    return 0;
  }
  s_pads.count = 0;
  if (s_bufs[0].status == 0) {
    s_pads.count = 1;
  }
  if (s_bufs[1].status == 0) {
    s_pads.count++;
  }
  return s_pads.count;
}

/* A port's buffer, if a controller answered there. */
PadBuf *Input::PortBuffer(int port) {
  if (s_started == 0) {
    return 0;
  }
  if (port > s_portCount - 1 || port < 0) {
    return 0;
  }
  if (s_portBufs[port].status == 0) {
    return &s_portBufs[port];
  }
  return 0;
}

int Input::Start(int multitap, int ports) {
  int i;
  if (multitap != 0) {
    return 0;
  }
  EnterCriticalSection();
  InitCARD(0);
  ExitCriticalSection();
  StartCARD();
  _bu_init();
  PadInitDirect((unsigned char *)&s_bufs[0], (unsigned char *)&s_bufs[1]);
  s_ports = s_defaultPorts;
  for (i = 0; i < INPUT_PORTS; i++) {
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

int Input::Init(int multitap, int ports) {
  if (Start(multitap, ports) == 0) {
    return 0;
  }
  InputEvents::s_lastPads = FindPads();
  s_ready = 1;
  return 1;
}

int Input::Stop(void) {
  if (s_started == 0) {
    return 0;
  }
  StopCARD();
  PadStopCom();
  s_started = 0;
  return 1;
}
