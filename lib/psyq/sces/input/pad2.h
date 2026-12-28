/* The boot executable's pad layer: the types its event functions and analog
 * sticks share (as the game's lib/psyq/langimg/input/pad2.h has them). */
#ifndef SCES_PAD2_H
#define SCES_PAD2_H

#include "input.h"

/* What a handler's callback is given. */
typedef struct Ev {
    int val;
    int port;
    unsigned short cur;
    unsigned short pressed;
    unsigned short released;
    unsigned short old;
} Ev;

typedef void (*Cb)(Ev *ev, int arg, int id);

/* A handler: its callbacks for the controller's type, each digital and
 * analog button, the axes and any analog change (0x98 bytes). */
typedef struct H {
    int id;
    Cb type;
    Cb dig[15];
    Cb ana[16];
    Cb axis[4];
    Cb anaAny;
} H;

/* The analog stick's state as InputReadAnalog returns it. */
typedef struct Ana {
    unsigned short buttons;
    int x4;
    int x8;
    int xC;
    int x10;
} Ana;

#endif
