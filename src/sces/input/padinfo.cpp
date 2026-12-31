/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): a port's controller mode (the game's
 * Input::PortMode). GCC 2.8.1, as the Makefile says.
 *
 * The layer was one object here, and its data is defined here, the first of
 * its modules, in the original's order: its .data (0x801BFD98-0x801BFE54),
 * then its .bss (0x801CE678-0x801CE780: the uninitialized members, which
 * cc1plus writes in the reverse of the order input.h declares them). A word
 * nothing reads is a member of its own. */

#include "input.h"
#include <libpad.h>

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
int Input::s_ready = 0;
unsigned short InputEvents::s_digitalHeld[INPUT_PORTS] = {0, 0};
unsigned short InputEvents::s_analogHeld[INPUT_PORTS] = {0, 0};
unsigned char InputEvents::s_pollMask = 0xFF; /* both ports, and the rest */
int Input::s_modes = 0xFFFF;                  /* every type */
InputHandler *InputEvents::s_handlers = 0;

PadBuf Input::s_bufs[INPUT_PORTS];
PadBuf *Input::s_portBufs;
InputPads Input::s_pads;
InputMotors Input::s_motors[INPUT_PORTS];
int Input::s_motorsSpare; /* unread */
InputPorts Input::s_ports;
int Input::s_portCount;
int Input::s_portCountSpare; /* unread */
InputPads Input::s_toldTypes;
unsigned short InputButtons::s_buttons;
unsigned short InputButtons::s_spare; /* unread */
int InputButtons::s_spareWord;        /* unread */
int InputSticks::s_deadZone[INPUT_PORTS][INPUT_AXES];
int InputSticks::s_scale[INPUT_PORTS][INPUT_AXES];
InputAnalog InputSticks::s_state;
int InputSticks::s_stateSpare; /* unread */
int InputSticks::s_centre[INPUT_PORTS][INPUT_AXES];
InputPads *InputEvents::s_lastPads;
void *InputEvents::s_context;

int Input::PortMode(int port) {
  return PadInfoMode(s_ports.port[port], InfoModeCurExOffs, 0);
}
