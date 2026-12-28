/* libpad PADIF: the steps of a port's exchange in the vertical blank's
 * interrupt (padIntFunc, which PADMAIN's handler runs one by one): the
 * address byte, the command, the multitap's or the controller's ID, the
 * command's data and the answer, and the actuators' data sent with it.
 *
 * psy-q-decomp has no libpad: written here from 4.3's PADIF.OBJ and 4.4's
 * (VERSION), with dcb_decomp's 4.7 libpad (libpad_pdresres_2.c, MIT,
 * lib/psyq/LICENSES/dcb_decomp.txt) as a guide. */

#include "libpad.h"
#include "sdkpad.h"

void setRC2wait(u_long n);
int _padSioRW(PadPort *p, int data);
int _padSioRW2(PadPort *p, int data);
int _padClrIntSio0(void);
void _padWaitRXready(void);

typedef struct PadSio {
    u_char data; /* 0x0 */
    u_char unk1[3];
    u_short stat; /* 0x4 */
    u_short unk6[4];
    u_short baud; /* 0xE */
} PadSio;

extern int (*_padFuncSendAuto)(PadPort *p);
extern void (*_padFuncGetGunPos)(void);
extern void (*_padFuncSetGunPort)(void);
extern void (*_padFuncCurrLimit)(PadPort *p);
extern u_char (*_padFuncGetTxd)(PadPort *p, int flag);
extern void (*_padFuncRecvAuto)(PadPort *p);
extern void (*_padFuncClrCmdNo)(PadPort *p);
extern void (*_padFuncNextPort)(long r);
extern PadPort *_padInfoDir;
extern long _padSioChan;
extern long _padChanStart;
extern long _padGunExec;
extern long _padModeMtap;
extern long _padFixResult[2];

static int padSendAddr(PadPort *p);
static int padSendCmd(PadPort *p);
static int padRecvId(PadPort *p);
static int padSendData(PadPort *p);
static int padSendAct(PadPort *p);

static long padDataLeft = 0; /* the answer's bytes still to come */
static volatile PadSio *padSio = (PadSio *)0x1F801040;
static long padMtap = 0; /* a multitap's on the port */
#if VERSION >= 44
static long padMtapData = 0; /* the multitap's data's sent */
#endif
int (*padIntFunc[])(PadPort *p) = {padSendAddr, padSendCmd, padRecvId, padSendData, padSendAct};

static int padSendAddr(PadPort *p) {
    padMtap = _padFuncSendAuto(p);
    *p->rx = 0;
    return _padSioRW(p, -2);
}

static int padSendCmd(PadPort *p) {
    if (_padSioChan == _padChanStart && _padGunExec != 0) {
        _padFuncGetGunPos();
        _padFuncSetGunPort();
    }
    if (padMtap != 0) {
        _padFuncSendAuto(p->first);
        _padFuncSendAuto(p->first + 1);
    }
    if (p->cmd != 0) {
        return _padSioRW2(p, p->cmd);
    }
    return _padSioRW2(p, 0x42);
}

static int padRecvId(PadPort *p) {
    int r;

    if (padMtap != 0) {
        _padFuncSendAuto(p->first + 2);
        _padFuncSendAuto(p->first + 3);
    }
    r = _padSioRW2(p, p->cmd != 0 ? 0 : _padModeMtap);
#if VERSION >= 44
    if (r >= 0) {
        padDataLeft = (r & 0xF) * 2;
        if (padDataLeft == 0) {
            padDataLeft = 0x20;
        }
        r = 0;
    }
    return r;
#else
    if (r < 0) {
        return r;
    }
    if (!(r & 0xF0)) {
        return -9;
    }
    padDataLeft = (r & 0xF) * 2;
    if (padDataLeft == 0) {
        padDataLeft = 0x20;
    }
    return 0;
#endif
}

static int padSendData(PadPort *p) {
    int r;
    int flag;

    flag = 0;
#if VERSION >= 44
    if (_padModeMtap != 0 && (*p->rx >> 4) == 8) {
        flag = p->cmd == 0;
    }
    padMtapData = flag;
    if (!flag) {
        _padFuncCurrLimit(p);
    }
    r = _padSioRW2(p, _padFuncGetTxd(p, padMtapData));
    if (r == 0x5A || r == 0 || r < 0) {
        return r;
    }
    return -4;
#else
    if ((*p->rx >> 4) == 8) {
        flag = p->cmd == 0;
    }
    r = _padSioRW2(p, _padFuncGetTxd(p, flag));
    if (r == 0x5A || r == 0 || r < 0) {
        return r;
    }
    return -9;
#endif
}

static int padSendAct(PadPort *p) {
    int i;
    int r;
    int mtap;
#if VERSION < 44
    int id;
#endif
    int chan;
    int n;
    PadPort *q;

#if VERSION >= 44
    if (padMtapData) {
        _padFuncCurrLimit(p);
    }
    mtap = padMtapData;
#else
    _padFuncCurrLimit(p);
    mtap = 0;
    if (_padModeMtap != 0) {
        id = *p->rx;
        if ((id >> 4) == 8) {
            mtap = p->cmd == 0;
        }
    }
#endif
    if (mtap) {
        for (i = -1; i < 4; i++) {
            if (--padDataLeft <= 0) {
                break;
            }
            if (i >= 0) {
                _padFuncCurrLimit(&p->first[i]);
            }
            r = _padSioRW2(p, _padFuncGetTxd(p, 1));
            if (r < 0) {
                return r;
            }
            setRC2wait(60);
            if (!_padClrIntSio0()) {
                return -3;
            }
        }
    }
#if VERSION >= 44
    q = NULL;
#endif
    chan = _padSioChan == 0;
    while (padDataLeft >= 2) {
        n = _padFixResult[chan];
        if (n < 0) {
            break;
        }
        if (n > 0) {
            q = _padInfoDir[chan].first + n - 1;
            _padFuncRecvAuto(q);
        }
        switch (_padFixResult[chan]) {
        case 4:
            _padFixResult[chan] = 3;
            break;
        case 3:
            _padFuncRecvAuto(q - 1);
            _padFixResult[chan] = 1;
            break;
        case 0:
        case 1:
            q = &_padInfoDir[chan];
            _padFuncRecvAuto(q);
            _padFuncClrCmdNo(q);
            _padFixResult[chan] = -1;
            break;
        }
        r = _padSioRW(p, _padFuncGetTxd(p, mtap));
        if (r < 0) {
            return r;
        }
        setRC2wait(60);
        if (!_padClrIntSio0()) {
            return -3;
        }
        padDataLeft--;
    }
    while (--padDataLeft > 0) {
        r = _padSioRW(p, _padFuncGetTxd(p, mtap));
        if (r < 0) {
            return r;
        }
#if VERSION >= 44
        if (padSio->baud != 0x22)
#endif
        {
            setRC2wait(60);
            if (!_padClrIntSio0()) {
                return -3;
            }
        }
    }
    _padWaitRXready();
    p->rx[p->unk44++] = padSio->data;
    _padFuncNextPort(0);
    return 0;
}
