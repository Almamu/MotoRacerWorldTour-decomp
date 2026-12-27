/* The developers' pad and memory card layer (lib/psyq/<target>/input/): not
 * Sony's code, though it's linked among Sony's objects (docs/libraries.md). */
#ifndef INPUT_H
#define INPUT_H

#include "psyq.h"

/* A controller's buffer as PadInitDirect fills it (34 bytes per port). */
typedef struct {
    char status;        /* 0 when a controller answered */
    unsigned char type; /* its type in the high nibble */
    unsigned char data[32];
} PadBuf;

/* The controllers found: how many, and each port's type (0 for none). */
typedef struct {
    int n;
    char type[2];
} PadTypes;

/* The controllers found, as the poll keeps them: how many, each port's
 * type and its state (PadTypes is its start). */
typedef struct PadSys {
    int n;
    signed char type[4];
    int state[2];
} PadSys;

/* The two ports' numbers for libpad (0x00 and 0x10). */
typedef struct {
    int port[2];
} PadPorts;

#ifdef __cplusplus
extern "C" {
#endif

int PadInfoMode(int port, int term, int offs);
int PadSetMainMode(int port, int offs, int lock);
void PadInitDirect(unsigned char *pad1, unsigned char *pad2);
void PadSetAct(int port, unsigned char *data, int len);
void PadStartCom(void);
void PadStopCom(void);
void InitCARD(long val);
long StartCARD(void);
long StopCARD(void);
void _bu_init(void);
/* A port's vibration: its motors' levels, the first in the low byte (padvib.c) */
int func_800B031C(int port, int level);

#ifdef __cplusplus
}
#endif

#endif
