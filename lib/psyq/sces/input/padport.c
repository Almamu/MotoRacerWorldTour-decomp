/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the controllers found, each port's type, and its buffer (the game's
 * InputFindPads, InputCheckPort, InputPortBuf). Not Sony's code; GCC 2.8.1,
 * as the Makefile says. */

#include "input.h"

extern int gInputStarted; /* started */
extern PadBuf D_801CE678[2];
extern PadBuf *D_801CE6BC;
extern PadTypes D_801CE6C0;
extern int gInputPortCount; /* ports in use */
extern PadTypes D_801CE6E8;

/* The controllers found, and each port's type. */
PadTypes *InputFindPads(void) {
    int i;
    if (gInputStarted == 0) {
        return 0;
    }
    D_801CE6C0.n = 0;
    for (i = 0; i < 2; i++) {
        D_801CE6C0.type[i] = 0;
        D_801CE6E8.type[i] = 0;
    }
    if (D_801CE678[0].status == 0) {
        D_801CE6C0.n++;
        D_801CE6C0.type[0] = D_801CE678[0].type >> 4;
    }
    if (D_801CE678[1].status == 0) {
        D_801CE6C0.n++;
        D_801CE6C0.type[1] = D_801CE678[1].type >> 4;
    }
    return &D_801CE6C0;
}

/* Port p's type, again. */
PadTypes *InputCheckPort(int p) {
    if (gInputStarted == 0) {
        return 0;
    }
    D_801CE6C0.type[p] = 0;
    if (D_801CE678[p].status == 0) {
        D_801CE6C0.type[p] = D_801CE678[p].type >> 4;
    }
    return &D_801CE6C0;
}

/* Port p's buffer, if a controller answered there. */
PadBuf *InputPortBuf(int p) {
    if (gInputStarted == 0) {
        return 0;
    }
    if (p > gInputPortCount - 1 || p < 0) {
        return 0;
    }
    if (D_801CE6BC[p].status == 0) {
        return &D_801CE6BC[p];
    }
    return 0;
}
