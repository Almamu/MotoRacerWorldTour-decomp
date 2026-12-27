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

extern int D_800C3BB0;
extern int D_800C3BB8;
extern unsigned char D_800C3BBC[];
extern int D_800C3BC4[];
extern int D_800C3C44[];
extern int D_800C3C4C[];
extern int D_800C3C64;
extern unsigned short D_800C3C68[];
extern unsigned short D_800C3C6C[];
extern unsigned char D_800C3C70;
extern int D_800C3C74;
extern void *D_800C3C78;
extern int D_800C3C7C;
extern PadBuf D_800DE2F8[];
typedef struct PadSys {
    int n;
    signed char type[4];
    int state[2];
} PadSys;
extern PadSys D_800DE340;
extern signed char D_800DE344[];
extern int D_800DE348[];
extern short D_800DE350[];
extern int D_800DE358[];
extern int D_800DE360;
extern PadTypes D_800DE368; /* the types the handlers were last told (n unused) */
extern int D_800DE398[][4];
extern int D_800DE3B8[][4];
extern Ana D_800DE3D8;
extern int D_800DE3F0[][4];
extern int D_800DE410;
extern int D_800DE414;
extern unsigned short D_800DE418;

PadBuf *func_800AEA30(int port);
int func_800AE964(int port);
int func_800AE7C8(int port);
int func_800AE800(int port, int mode);
unsigned short *func_800B01A0(int port, int digital);
int PadGetState(int port);
int PadSetActAlign(int port, unsigned char *data);

#endif
