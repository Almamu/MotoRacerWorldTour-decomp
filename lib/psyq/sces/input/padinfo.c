/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * port p's controller mode (the game's InputPortMode). Not Sony's code; GCC 2.8.1, as the Makefile says.
 *
 * The layer was one object here, and its data is defined here, the first of
 * its modules, in the original's order: its .data (0x801BFD98-0x801BFE54),
 * then its .bss (0x801CE678-0x801CE780, uninitialized globals, which maspsx
 * puts in .bss in the order they're defined). A word nothing reads is a
 * variable of its own. */

#include "pad2.h"

int gInputStarted = 0; /* started */
int D_801BFD9C = 0;
int D_801BFDA0 = 0; /* stop at the first callback */
unsigned char D_801BFDA4[8] = {0x00, 0x01, 0xFF, 0xFF,
                               0xFF, 0xFF, 0x00, 0x00}; /* the actuators' alignment */
int D_801BFDAC[16] = {0x10,  0x40,  0x80,  0x20, 0x1000, 0x4000, 0x8000, 0x2000, 0x400,
                      0x100, 0x800, 0x200, 0x8,  0x1,    0x2,    0x4}; /* each button's bit */
int D_801BFDEC[8] = {0, 1, 2, 3, 0x10, 0x11, 0x12, 0x13};
PadPorts D_801BFE0C = {{0x00, 0x10}}; /* the ports' numbers */
int D_801BFE14[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
int D_801BFE2C[2] = {-1, -1};          /* each port's mode */
int D_801BFE34[2] = {-1, -1};          /* each port's main mode to set, or -1 */
int D_801BFE3C = 0;                    /* started */
unsigned short D_801BFE40[2] = {0, 0}; /* each port's digital buttons */
unsigned short D_801BFE44[2] = {0, 0}; /* each port's analog buttons */
unsigned char D_801BFE48 = 0xFF;       /* the ports to poll */
int D_801BFE4C = 0xFFFF;               /* the modes taken */
void *D_801BFE50 = 0;                  /* the handlers last polled */

PadBuf D_801CE678[2];
PadBuf *D_801CE6BC;
PadSys D_801CE6C0;
unsigned char D_801CE6D0[2][2]; /* each port's motors */
int D_801CE6D4;
int D_801CE6D8[2];   /* the ports' numbers */
int gInputPortCount; /* ports in use */
int D_801CE6E4;
PadSys D_801CE6E8; /* the types the handlers were last told (n unused) */
unsigned short D_801CE6F8;
unsigned short D_801CE6FA[3];
int gInputDeadZone[2][4]; /* dead zones */
int gInputScale[2][4];    /* divisors */
Ana D_801CE740;           /* the analog stick's state */
int D_801CE754;
int gInputCentre[2][4]; /* centres */
int D_801CE778;
int D_801CE77C;

int InputPortMode(int p) {
    return PadInfoMode(D_801CE6D8[p], 3, 0);
}
