/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the controllers found, each port's type, and its buffer (the game's
 * InputFindPads, InputCheckPort, InputPortBuf). Not Sony's code; GCC 2.8.1,
 * as the Makefile says. */

#include "input.h"

extern int gInputStarted; /* started */
extern PadBuf gInputBufs[2];
extern PadBuf *gInputBufPtr;
extern PadTypes gInputPads;
extern int gInputPortCount; /* ports in use */
extern PadTypes gInputToldTypes;

/* The controllers found, and each port's type. */
PadTypes *InputFindPads(void) {
    int i;
    if (gInputStarted == 0) {
        return 0;
    }
    gInputPads.n = 0;
    for (i = 0; i < 2; i++) {
        gInputPads.type[i] = 0;
        gInputToldTypes.type[i] = 0;
    }
    if (gInputBufs[0].status == 0) {
        gInputPads.n++;
        gInputPads.type[0] = gInputBufs[0].type >> 4;
    }
    if (gInputBufs[1].status == 0) {
        gInputPads.n++;
        gInputPads.type[1] = gInputBufs[1].type >> 4;
    }
    return &gInputPads;
}

/* Port p's type, again. */
PadTypes *InputCheckPort(int p) {
    if (gInputStarted == 0) {
        return 0;
    }
    gInputPads.type[p] = 0;
    if (gInputBufs[p].status == 0) {
        gInputPads.type[p] = gInputBufs[p].type >> 4;
    }
    return &gInputPads;
}

/* Port p's buffer, if a controller answered there. */
PadBuf *InputPortBuf(int p) {
    if (gInputStarted == 0) {
        return 0;
    }
    if (p > gInputPortCount - 1 || p < 0) {
        return 0;
    }
    if (gInputBufPtr[p].status == 0) {
        return &gInputBufPtr[p];
    }
    return 0;
}
