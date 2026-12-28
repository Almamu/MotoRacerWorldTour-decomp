/* libpad PADPORTD: PadInitDirect (the ports' records and buffers, the
 * functions the other modules reach through PADMAIN's pointers) and those
 * functions: the next port's exchange, a record's info cleared, the
 * command's next byte, the actuators the current allows, a record's port
 * and a port's record.
 *
 * psy-q-decomp has no libpad: written here from 4.3's PADPORTD.OBJ (4.4's is
 * the same but for the record's layout), with dcb_decomp's 4.7 libpad
 * (libpad_pddirini.c, libpad_pddirres.c, MIT,
 * lib/psyq/LICENSES/dcb_decomp.txt) as a guide. */

#include "libpad.h"

void bzero(void *p, int n);
void _padInitDirSeq(void);
void _padSetVsyncParam(void);
int _padInitSioMode(PadPort *p);
void _dirFailAuto(PadPort *p, long r);

typedef struct PadSio {
    u_char data; /* 0x0 */
    u_char unk1[3];
    u_short stat; /* 0x4 */
    u_short unk6;
    u_short mode; /* 0x8 */
    u_short ctrl; /* 0xA */
} PadSio;

extern void (*_padFuncNextPort)(long r);
extern void (*_padFuncClrInfo)(PadPort *p);
extern int (*_padFuncGetTxd)(PadPort *p);
extern void (*_padFuncCurrLimit)(PadPort *p);
extern int (*_padFuncPtr2Port)(PadPort *p);
extern PadPort *(*_padFuncPort2Info)(int port);
extern void (*_padFuncClrCmdNo)(PadPort *p);
extern PadPort *_padInfoDir;
extern long _padIntExec;
extern long _padSioChan;
extern long _padSioState;
extern long _padTotalCurr;
extern long _padModeMtap;
extern long _padChanStop;
extern long _padFixResult[2];

static volatile PadSio *padSio = (PadSio *)0x1F801040;
static u_char padRxBuf[0x46]; /* each port's answer, 0x23 bytes */
static u_char padTxBuf[0x46]; /* and what's sent */
static PadPort padPorts[2];

static void padNextPort(long r);
static void padClrInfo(PadPort *p);
static void padClrCmdNo(PadPort *p);
static int padGetTxd(PadPort *p);
static void padCurrLimit(PadPort *p);
static int padPtr2Port(PadPort *p);
static PadPort *padPort2Info(int port);

void PadInitDirect(u_char *pad1, u_char *pad2) {
    int i;
    int j;
    PadPort *p;
    u_char *d;

    _padIntExec = 0;
    _padModeMtap = 0;
    _padInitDirSeq();
    _padInfoDir = padPorts;
    _padFuncNextPort = padNextPort;
    _padFuncClrInfo = padClrInfo;
    _padFuncGetTxd = padGetTxd;
    _padFuncCurrLimit = padCurrLimit;
    _padFuncPtr2Port = padPtr2Port;
    _padFuncPort2Info = padPort2Info;
    _padFuncClrCmdNo = padClrCmdNo;
    bzero(padPorts, sizeof(padPorts));
    padPorts[0].unk30 = pad1;
    padPorts[1].unk30 = pad2;
    p = padPorts;
    for (i = 0; i < 2; i++, p++) {
        p->first = NULL;
        p->unk10 = p;
        p->unk30[0] = 0xFF;
        p->unk30[1] = 0;
        p->rx = padRxBuf + i * 0x23;
        p->unk40 = padTxBuf + i * 0x23;
        d = p->alignBuf;
        for (j = 0; j < 6; j++) {
            *d++ = 0xFF;
        }
    }
    _padSetVsyncParam();
    _padIntExec = 1;
}

static void padClrInfo(PadPort *p) {
    int i;
    u_char *q;

    if (p->state != 0) {
        p->state = 0;
        p->seq = 0;
        p->unkE6 = 0;
        p->send = NULL;
        p->recv = NULL;
        p->nModes = 0;
        p->curMode = 0;
        p->unkE6 = 0;
        p->nActs = 0;
        p->nBlocks = 0;
        p->modes = NULL;
        p->acts = NULL;
        p->blocks = NULL;
        q = p->alignBuf;
        for (i = 0; i < 6; i++) {
            *q++ = 0xFF;
        }
    }
}

static void padNextPort(long r) {
    PadPort *p;
    int done;

    do {
        p = &padPorts[_padSioChan];
        if (r != -9) {
            if (r == 0) {
                _padFixResult[_padSioChan] = 0;
            } else {
                _dirFailAuto(p, r);
                padClrCmdNo(p);
            }
        }
        _padSioState = 0;
        padSio->ctrl = 0;
        _padSioChan++;
        done = _padChanStop < _padSioChan ? 1 : _padInitSioMode(&padPorts[_padSioChan]);
        r = 0xFFFF;
    } while (!done);
}

static void padClrCmdNo(PadPort *p) {
    u_char cmd = p->cmd;

    p->cmd = 0;
    p->prevCmd = cmd;
}

static int padGetTxd(PadPort *p) {
    int i = p->unk45 - 3;

    switch (p->cmd) {
    case 0:
        if (i < 6 && p->actOn[i] == 0) {
            return 0;
        }
        if (i < p->actLen) {
            return p->act[i];
        }
        return 0;
    case 0x4D:
        return i < p->len ? p->data[i] : 0xFF;
    }
    return i < p->len ? p->data[i] : 0;
}

static void padCurrLimit(PadPort *p) {
    int i;
    int j;
    int n;
    int found;
    int power;
    u_char mask;
    u_char *align;
    u_char *act;

    bzero(p->actOn, 6);
    if (p->unkE6 != 0 && p->act != NULL) {
        n = p->actLen < 7 ? p->actLen : 6;
        for (i = 0; i < p->nActs; i++) {
            found = 0;
            mask = p->acts[i * 5 + 2] ? 0xFF : 1;
            align = p->alignBuf;
            act = p->act;
            for (j = 0; j < n; align++, j++, act++) {
                if (*align == i && (*act & mask)) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                power = _padTotalCurr + p->acts[i * 5 + 3];
                if (power < 0x3D) {
                    _padTotalCurr = power;
                } else {
                    found = 0;
                }
            }
            if (found) {
                align = p->alignBuf;
                act = p->actOn;
                for (j = 0; j < n; j++, act++) {
                    if (*align++ == i) {
                        *act = 1;
                    }
                }
            }
        }
    } else if ((p->unkE8 == 4 || p->unkE8 == 5 || p->unkE8 == 7) && p->unkE6 == 0 &&
               p->actLen >= 2) {
        if ((p->act[0] & 0xC0) == 0x40 && (p->act[1] & 1) && _padTotalCurr + 10 < 0x3D) {
            p->actOn[1] = 1;
            p->actOn[0] = 1;
            _padTotalCurr += 10;
        }
    } else if (p->unkE8 == 3) {
        p->actOn[0] = 1;
    } else if (p->unkE6 == 0) {
        for (j = 0; j < 6; j++) {
            p->actOn[j] = 1;
        }
    }
}

static int padPtr2Port(PadPort *p) {
    int i;

    for (i = 0; i < 2; i++) {
        if (p == &padPorts[i]) {
            return (i + 1) * 16;
        }
    }
    return 0xFF;
}

static PadPort *padPort2Info(int port) {
    PadPort *p = padPorts;

    if (port & 0xF0) {
        p = &padPorts[1];
    }
    return p;
}
