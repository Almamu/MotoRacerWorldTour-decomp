/* libpad: the controllers read directly (PadInitDirect's buffers), their
 * modes and their actuators, as the developers' pad layer
 * (lib/psyq/<target>/input/) calls it. Written from its use and the SDK's
 * documentation: lib/psyq/include/ holds no Sony header. */
#ifndef _LIBPAD_H_
#define _LIBPAD_H_

/* PadInfoMode's term: what it tells of a port's controller */
#define InfoModeCurID 1     /* its current ID */
#define InfoModeCurExID 2   /* its extended ID (0: no modes to switch) */
#define InfoModeCurExOffs 3 /* the offset of its current mode */
#define InfoModeIdTable 4   /* its table of IDs */

/* PadGetState's states of a port */
#define PadStateDiscon 0   /* no controller */
#define PadStateFindPad 1  /* one found */
#define PadStateFindCTP1 2 /* a controller without modes (a digital pad) */
#define PadStateFindCTP2 3
#define PadStateReqInfo 4 /* its information asked for */
#define PadStateExecCmd 5 /* a command running */
#define PadStateStable 6  /* ready: its modes and actuators can be set */

#ifdef __cplusplus
extern "C" {
#endif

void PadInitDirect(unsigned char *pad1, unsigned char *pad2);
void PadStartCom(void);
void PadStopCom(void);
int PadGetState(int port);
int PadInfoMode(int port, int term, int offs);
int PadSetMainMode(int port, int offs, int lock);
/* The actuators' levels the controller is sent (len bytes from data), and
 * their alignment in its command */
void PadSetAct(int port, unsigned char *data, int len);
int PadSetActAlign(int port, unsigned char *data);

#ifdef __cplusplus
}
#endif

#endif
