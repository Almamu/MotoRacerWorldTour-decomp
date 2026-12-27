/* The developers' pad layer, its first object (after libgte's PATCHGTE): the
 * controllers' modes, the ports found, and starting and stopping the pads and
 * the memory cards. Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "input.h"

/* Its data, as the original laid it out: .data (0x800C3BB0-0x800C3C54), then
 * .bss (0x800DE2F8-0x800DE378: uninitialized globals, which maspsx puts in
 * .bss in the order they're defined). Most of the tables are the second
 * object's (pad2.h). A word nothing reads is a variable of its own. */
int D_800C3BB0 = 0; /* started */
int D_800C3BB4 = 0;
int D_800C3BB8 = 0; /* stop at the first callback */
unsigned char D_800C3BBC[8] = {0x00, 0x01, 0xFF, 0xFF,
                               0xFF, 0xFF, 0x00, 0x00}; /* the actuators' alignment */
int D_800C3BC4[16] = {0x10,  0x40,  0x80,  0x20, 0x1000, 0x4000, 0x8000, 0x2000, 0x400,
                      0x100, 0x800, 0x200, 0x8,  0x1,    0x2,    0x4}; /* each button's bit */
int D_800C3C04[8] = {0, 1, 2, 3, 0x10, 0x11, 0x12, 0x13};
PadPorts D_800C3C24 = {{0x00, 0x10}}; /* the ports' numbers */
int D_800C3C2C[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
int D_800C3C44[2] = {-1, -1}; /* each port's mode */
int D_800C3C4C[2] = {-1, -1}; /* each port's main mode to set, or -1 */

extern int D_800C3C64;

PadBuf D_800DE2F8[2];
PadBuf *D_800DE33C;
PadTypes D_800DE340; /* with the ports' state after it, pad2.h's PadSys */
int D_800DE348[2];
unsigned char D_800DE350[2][2]; /* each port's motors */
int D_800DE354;
PadPorts D_800DE358;
int D_800DE360; /* ports in use */
int D_800DE364;
PadTypes D_800DE368; /* the types the handlers were last told */
int D_800DE370[2];

extern PadTypes *D_800DE410;

void func_800B043C(void);
void func_800B045C(void);
int func_800AEFE4(int a, int b, int c, int d);
int func_800AF048(int a, int b, int c, int d);
int func_800AF0AC(int a, int b, int c, int d);

int func_800AE7C8(int p) {
    return PadInfoMode(D_800DE358.port[p], 3, 0);
}

/* Sets port p's main mode (analog or not), retrying for 100 frames. */
int func_800AE800(int p, int mode) {
    int n = 100;
    int r = PadInfoMode(D_800DE358.port[p], 2, 0);
    if (r != 0) {
        while (PadSetMainMode(D_800DE358.port[p], mode, 0) == 0) {
            VSync(10);
            if (--n < 0) {
                r = -1;
                break;
            }
        }
    }
    return r;
}

PadTypes *func_800AE8A8(void) {
    int i;
    if (D_800C3BB0 == 0) {
        return 0;
    }
    D_800DE340.n = 0;
    for (i = 0; i < 2; i++) {
        D_800DE340.type[i] = 0;
        D_800DE368.type[i] = 0;
    }
    if (D_800DE2F8[0].status == 0) {
        D_800DE340.n++;
        D_800DE340.type[0] = D_800DE2F8[0].type >> 4;
    }
    if (D_800DE2F8[1].status == 0) {
        D_800DE340.n++;
        D_800DE340.type[1] = D_800DE2F8[1].type >> 4;
    }
    return &D_800DE340;
}

PadTypes *func_800AE964(int p) {
    PadTypes *t;
    char *type;
    PadBuf *buf;

    if (D_800C3BB0 == 0) {
        return 0;
    }
    t = &D_800DE340;
    type = t->type;
    buf = D_800DE2F8;
    type[p] = 0;
    if (buf[p].status == 0) {
        type[p] = buf[p].type >> 4;
    }
    return t;
}

int func_800AE9CC(void) {
    if (D_800C3BB0 == 0) {
        return 0;
    }
    D_800DE340.n = 0;
    if (D_800DE2F8[0].status == 0) {
        D_800DE340.n = 1;
    }
    if (D_800DE2F8[1].status == 0) {
        D_800DE340.n++;
    }
    return D_800DE340.n;
}

/* Port p's buffer, if a controller answered there. */
PadBuf *func_800AEA30(int p) {
    if (D_800C3BB0 == 0) {
        return 0;
    }
    if (p > D_800DE360 - 1 || p < 0) {
        return 0;
    }
    if (D_800DE33C[p].status == 0) {
        return &D_800DE33C[p];
    }
    return 0;
}

int func_800AEAA0(int a, int n) {
    int i;
    if (a != 0) {
        return 0;
    }
    EnterCriticalSection();
    InitCARD(0);
    ExitCriticalSection();
    StartCARD();
    _bu_init();
    PadInitDirect((unsigned char *)&D_800DE2F8[0], (unsigned char *)&D_800DE2F8[1]);
    D_800DE358 = D_800C3C24;
    for (i = 0; i < 2; i++) {
        PadSetAct(D_800DE358.port[i], D_800DE350[i], 2);
    }
    func_800B043C();
    D_800DE360 = n;
    D_800DE33C = D_800DE2F8;
    D_800C3BB4 = a;
    D_800C3BB0 = 1;
    func_800AF048(0x80, 0x80, 0x80, 0x80);
    func_800AF0AC(0x1E, 0x1E, 0x1E, 0x1E);
    func_800AEFE4(0x100, 0x100, 0x100, 0x100);
    return n < 3;
}

int func_800AEBF0(int a, int n) {
    if (func_800AEAA0(a, n) == 0) {
        return 0;
    }
    D_800DE410 = func_800AE8A8();
    D_800C3C64 = 1;
    return 1;
}

int func_800AEC38(void) {
    if (D_800C3BB0 == 0) {
        return 0;
    }
    StopCARD();
    func_800B045C();
    D_800C3BB0 = 0;
    return 1;
}
