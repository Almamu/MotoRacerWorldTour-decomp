/* The game's pad layer, its second object's types and data (lib/psyq/langimg/input/). */
#ifndef PAD2_H
#define PAD2_H

#include "input.h"

typedef struct Ev {
    int val;
    int port;
    unsigned short cur;
    unsigned short pressed;
    unsigned short released;
    unsigned short old;
} Ev;

typedef void (*Cb)(Ev *ev, int arg, int id);

typedef struct H {
    int id;
    Cb type;
    Cb dig[15];
    Cb ana[16];
    Cb axis[4];
    Cb anaAny;
} H;

typedef struct Ana {
    unsigned short buttons;
    int x4;
    int x8;
    int xC;
    int x10;
} Ana;

extern int gInputStarted;
extern int gInputStopAtFirst;
extern unsigned char gInputActAlign[];
extern int gInputButtonBits[];
extern int gInputPortModes[];
extern int gInputMainModes[];
extern int gInputReady;
extern unsigned short gInputDigital[];
extern unsigned short gInputAnalog[];
extern unsigned char gInputPollMask;
extern int gInputModes;
extern void *gInputHandlers;
extern int gInputRumbleModes;
extern PadBuf gInputBufs[];
extern PadSys gInputPads;
extern short gInputMotors[];
extern int gInputPorts[];
extern int gInputPortCount;
extern PadTypes gInputToldTypes; /* the types the handlers were last told (n unused) */
extern int gInputDeadZone[][4];
extern int gInputScale[][4];
extern Ana gInputAnalogState;
extern int D_800DE3EC;
extern int gInputCentre[][4];
extern int gInputLastPads;
extern int gInputHandlerArg;
extern unsigned short gInputButtonsRead;
extern unsigned short D_800DE41A[3];

PadBuf *InputPortBuf(int port);
int InputCheckPort(int port);
int InputPortMode(int port);
int InputSetMainMode(int port, int mode);
unsigned short *InputButtons(int port, int digital);
/* The handlers' events (padana.c, padrel.c, padsel.c): a port's digital or
 * analog buttons to its handler's callbacks (test: only whether one is held),
 * all of them released, and every port's released when the handlers change */
Ana *InputReadAnalog(int port);
int InputDigitalEvents(int port, H *h, int arg, int test);
void InputDigitalRelease(int port, H *h, int arg);
int InputAnalogEvents(int port, H *h, int arg, int test);
void InputAnalogRelease(int port, H *h, int arg);
void InputReleaseAll(H *h, int arg);
int PadGetState(int port);
int PadSetActAlign(int port, unsigned char *data);

#endif
