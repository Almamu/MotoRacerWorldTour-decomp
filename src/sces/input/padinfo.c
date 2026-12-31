/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): a port's controller mode (the game's
 * InputPortMode). GCC 2.8.1, as the Makefile says.
 *
 * The layer was one object here, and its data is defined here, the first of
 * its modules, in the original's order: its .data (0x801BFD98-0x801BFE54),
 * then its .bss (0x801CE678-0x801CE780, uninitialized globals, which maspsx
 * puts in .bss in the order they're defined). A word nothing reads is a
 * variable of its own. */

#include "input.h"
#include <libpad.h>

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
int gInputReady = 0;
unsigned short gInputDigitalHeld[INPUT_PORTS] = {0, 0};
unsigned short gInputAnalogHeld[INPUT_PORTS] = {0, 0};
unsigned char gInputPollMask = 0xFF; /* both ports, and the rest */
int gInputModes = 0xFFFF;            /* every type */
InputHandler *gInputHandlers = 0;

PadBuf gInputBufs[INPUT_PORTS];
PadBuf *gInputPortBufs;
InputPads gInputPads;
InputMotors gInputMotors[INPUT_PORTS];
int gInputMotorsExtra; /* unread */
InputPorts gInputPorts;
int gInputPortCount;
int gInputPortCountExtra; /* unread */
InputPads gInputToldTypes;
unsigned short gInputButtonsRead;
unsigned short gInputButtonsExtra[3]; /* unread */
int gInputDeadZone[INPUT_PORTS][INPUT_AXES];
int gInputScale[INPUT_PORTS][INPUT_AXES];
InputAnalog gInputAnalogState;
int gInputAnalogExtra; /* unread */
int gInputCentre[INPUT_PORTS][INPUT_AXES];
InputPads *gInputLastPads;
void *gInputContext;

int InputPortMode(int port) {
  return PadInfoMode(gInputPorts.port[port], InfoModeCurExOffs, 0);
}
