/* The developers' pad layer, its first object (after libgte's PATCHGTE): the
 * controllers' modes, the ports found, and starting and stopping the pads and
 * the memory cards. Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "input.h"

extern int D_800C3BB0; /* started */
extern int D_800C3BB4;
extern PadPorts D_800C3C24;
extern int D_800C3C64;
extern PadBuf D_800DE2F8[2];
extern PadBuf *D_800DE33C;
extern PadTypes D_800DE340;
extern unsigned char D_800DE350[2][2];
extern PadPorts D_800DE358;
extern int D_800DE360;      /* ports in use */
extern PadTypes D_800DE368; /* the types the handlers were last told */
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
