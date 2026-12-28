/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * starting the pads (the game's InputStart, without the memory cards). Not
 * Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int gInputStarted; /* started */
extern int D_801BFD9C;
extern PadPorts D_801BFE0C; /* the ports' numbers, 0x00 and 0x10 */
extern PadBuf D_801CE678[2];
extern PadBuf *D_801CE6BC;
extern unsigned char D_801CE6D0[2][2]; /* each port's motors */
extern PadPorts D_801CE6D8;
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
    PadInitDirect((unsigned char *)&D_801CE678[0], (unsigned char *)&D_801CE678[1]);
    D_801CE6D8 = D_801BFE0C;
    /* a variable: the loop's bound is a register */
    ports = 2;
    for (i = 0; i < ports; i++) {
        PadSetAct(D_801CE6D8.port[i], D_801CE6D0[i], 2);
    }
    InputStartCom();
    gInputPortCount = n;
    D_801CE6BC = D_801CE678;
    D_801BFD9C = a;
    gInputStarted = 1;
    InputSetAnalogCentre(0x80, 0x80, 0x80, 0x80);
    InputSetDeadZone(0x1E, 0x1E, 0x1E, 0x1E);
    InputSetAnalogScale(0x100, 0x100, 0x100, 0x100);
    return n < 3;
}
