/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * starting the pads (the game's func_800AEAA0, without the memory cards). Not
 * Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int D_801BFD98; /* started */
extern int D_801BFD9C;
extern PadPorts D_801BFE0C; /* the ports' numbers, 0x00 and 0x10 */
extern PadBuf D_801CE678[2];
extern PadBuf *D_801CE6BC;
extern unsigned char D_801CE6D0[2][2]; /* each port's motors */
extern PadPorts D_801CE6D8;
extern int D_801CE6E0; /* ports in use */

void func_8013FD38(void);
int func_8013EDE4(int a, int b, int c, int d);
int func_8013EE2C(int a, int b, int c, int d);
int func_8013EE74(int a, int b, int c, int d);

/* Starts the pads with n ports in use (a must be 0): their buffers, actuators
 * and communication, and the analog sticks' defaults. */
int func_8013E9A8(int a, int n) {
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
    func_8013FD38();
    D_801CE6E0 = n;
    D_801CE6BC = D_801CE678;
    D_801BFD9C = a;
    D_801BFD98 = 1;
    func_8013EE2C(0x80, 0x80, 0x80, 0x80);
    func_8013EE74(0x1E, 0x1E, 0x1E, 0x1E);
    func_8013EDE4(0x100, 0x100, 0x100, 0x100);
    return n < 3;
}
