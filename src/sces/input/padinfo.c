/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md): port p's controller mode (the game's InputPortMode).
 * Not Sony's code; GCC 2.8.1, as the Makefile says.
 *
 * The layer was one object here, and its data is defined here, the first of
 * its modules, in the original's order: its .data (0x801BFD98-0x801BFE54),
 * then its .bss (0x801CE678-0x801CE780, uninitialized globals, which maspsx
 * puts in .bss in the order they're defined). A word nothing reads is a
 * variable of its own. */

#include "pad2.h"
#include <libpad.h>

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
int gInputReady = 0;               /* InputInit took the controllers found */
unsigned short gInputDigital[2] = {0, 0}; /* each port's digital buttons */
unsigned short gInputAnalog[2] = {0, 0};  /* each port's analog buttons */
unsigned char gInputPollMask = 0xFF;      /* the ports to poll */
int gInputModes = 0xFFFF;                 /* the modes taken */
void *gInputHandlers = 0;                 /* the handlers last polled */

PadBuf gInputBufs[2];
PadBuf *gInputBufPtr;
PadSys gInputPads;
unsigned char gInputMotors[2][2]; /* each port's motors */
int gInputMotorsExtra;            /* nothing reads it */
int gInputPorts[2];               /* the ports' numbers */
int gInputPortCount;              /* ports in use */
int gInputPortCountExtra;         /* nothing reads it */
PadSys gInputToldTypes; /* the types the handlers were last told (n unused) */
unsigned short gInputButtonsRead;
unsigned short gInputButtonsExtra[3]; /* nothing reads it */
int gInputDeadZone[2][4];             /* dead zones */
int gInputScale[2][4];                /* divisors */
Ana gInputAnalogState;                /* the analog stick's state */
int gInputAnalogExtra;                /* nothing reads it */
int gInputCentre[2][4];               /* centres */
int gInputLastPads;
int gInputHandlerArg;

int InputPortMode(int p) {
  return PadInfoMode(gInputPorts[p], InfoModeCurExOffs, 0);
}
