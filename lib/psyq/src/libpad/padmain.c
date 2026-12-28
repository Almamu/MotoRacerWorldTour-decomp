/* libpad PADMAIN: the pads' communication, run from the vertical blank's
 * interrupt (_padSetVsyncParam puts the handler's record together,
 * _padStartCom and _padStopCom put it in and take it out), the port's setup
 * before each exchange (_padInitSioMode) and the serial port's byte
 * exchanges (_padSioRW, _padSioRW2), with libpad's shared data: the
 * functions the other modules reach each other's through, the ports'
 * records and the communication's state.
 *
 * psy-q-decomp has no libpad: written here from 4.3's PADMAIN.OBJ and 4.4's
 * (VERSION), with dcb_decomp's 4.7 libpad (libpad_pdresres.c,
 * libpad_pdresres_2.c, libpad_pdmaiini.c, MIT,
 * lib/psyq/LICENSES/dcb_decomp.txt) as a guide. The executables lack
 * PadEnableCom and _padChkVsync (PADMAIN_LINKED_ONLY). */

#include "libpad.h"
#include "sdkpad.h"

int EnterCriticalSection(void);
void ExitCriticalSection(void);
long ChangeClearRCnt(long t, long m);
int SysEnqIntRP(int pri, void *rp);
int SysDeqIntRP(int pri, void *rp);
void setRC2wait(u_long n);
int chkRC2wait(void);

#ifndef PADMAIN_START_COM
#define PADMAIN_START_COM _padStartCom
#define PADMAIN_STOP_COM _padStopCom
#endif

#define RC2_COUNT ((volatile u_short *)0x1F801120)
#define RC2_MODE ((volatile u_short *)0x1F801124)
#define RC2_TARGET ((volatile u_short *)0x1F801128)

typedef struct PadSio {
    u_char data; /* 0x0 */
    u_char unk1[3];
    u_short stat; /* 0x4 */
    u_short unk6;
    u_short mode; /* 0x8 */
    u_short ctrl; /* 0xA */
    u_short unkC;
    u_short baud; /* 0xE */
} PadSio;

/* The interrupt handler's record (SysEnqIntRP's). */
typedef struct PadIntr {
    struct PadIntr *next;
    int (*func)(void);
    int (*verify)(void);
    long unkC;
} PadIntr;

extern u_long _waitTime;
extern u_long _startTime;
extern int (*padIntFunc[])(PadPort *p);

#if VERSION >= 44
static u_long padLibInfo[2] __attribute__((unused)) = {0x000C7350, 0x00440000};
#else
static u_long padLibInfo[2] __attribute__((unused)) = {0x250C7350, 0x0043539B};
#endif
void (*_padFuncNextPort)(long r) = NULL;
void (*_padFuncClrInfo)(PadPort *p) = NULL;
void *_padFuncGetTxd = NULL;
void *_padFuncCurrLimit = NULL;
void *_padFuncPtr2Port = NULL;
PadPort *(*_padFuncPort2Info)(int port) = NULL;
void *_padFuncSendAuto = NULL;
int (*_padFuncChkEng)(PadPort *p) = NULL;
void (*_padFuncRecvAuto)(PadPort *p) = NULL;
void (*_padFuncClrCmdNo)(PadPort *p) = NULL;
void (*_padFuncIntGun)(void) = NULL;
void *_padFuncSetGunPort = NULL;
void *_padFuncGetGunPos = NULL;
PadPort *_padInfoDir = NULL;
long _padIntExec = 0;
long _padGunExec = 0;
long _padSioChan = 0;
long _padSioState = 0;
long _padTotalCurr = 0;
long _padModeMtap = 0;
long _padChanStart = 0;
long _padChanStop = 1;
long _padFixResult[2] = {-1, -1};
static volatile u_long *padIStat = (u_long *)0x1F801070;
static volatile PadSio *padSio = (PadSio *)0x1F801040;
static long padVsync = 0;

static PadIntr padIntr;
static long padCount[2];

static int padIsVsync(void);
static int padIntPad(void);
static void padSioPort(PadPort *p);
int _padInitSioMode(PadPort *p);
int _padClrIntSio0(void);
void _padWaitRXready(void);

#ifndef PADMAIN_LINKED_ONLY
int PadEnableCom(int mode) {
    int old = (_padChanStop << 1) | (_padChanStart == 0);

    if (old != mode) {
        _padIntExec = 0;
        if (mode & 1) {
            _padChanStart = 0;
            if (padCount[0] >= 150) {
                _padFuncClrInfo(_padInfoDir);
            }
            padCount[0] = 0;
        } else {
            _padChanStart = 1;
        }
        if (mode & 2) {
            _padChanStop = 1;
            if (padCount[1] >= 150) {
                _padFuncClrInfo(_padInfoDir + 1);
            }
            padCount[1] = 0;
        } else {
            _padChanStop = 0;
        }
        _padIntExec = 1;
    }
    return old;
}
#endif

void _padSetVsyncParam(void) {
    padIntr.func = padIntPad;
    padIntr.verify = padIsVsync;
    padIntr.next = NULL;
    padIntr.unkC = 0;
}

static int padIsVsync(void) {
    if (!(padIStat[1] & 1)) {
        return 0;
    }
    if (!(padIStat[0] & 1)) {
        return 0;
    }
    if (_padFuncIntGun != NULL) {
        _padFuncIntGun();
    }
    return 1;
}

static int padIntPad(void) {
#if VERSION >= 44
    if (padSio->ctrl & 2) {
        padSio->ctrl = 0;
        return 0;
    }
#endif
    padVsync = 1;
    if (_padChanStart != 0 && padCount[0] < 150) {
        padCount[0]++;
    }
    if (_padChanStop == 0 && padCount[1] < 150) {
        padCount[1]++;
    }
    if (_padIntExec != 0 && _padChanStart <= _padChanStop) {
        _padSioState = 0;
        _padSioChan = _padChanStart;
        if (_padInitSioMode(&_padInfoDir[_padChanStart]) == 0) {
            _padFuncNextPort(0xFFFF);
        }
        _padTotalCurr = 0;
        while (_padSioChan <= _padChanStop) {
            padSioPort(&_padInfoDir[_padSioChan]);
        }
        padSio->baud = 0x88;
    }
    return 0;
}

#ifndef PADMAIN_LINKED_ONLY
int _padChkVsync(void) {
    long r = padVsync;

    padVsync = 0;
    return r;
}
#endif

void PADMAIN_START_COM(void) {
    volatile u_long *p;

    _padIntExec = 0;
    EnterCriticalSection();
    SysDeqIntRP(2, &padIntr);
    SysEnqIntRP(2, &padIntr);
    p = padIStat;
    p[0] = -2;
    p[1] |= 1;
    ChangeClearRCnt(3, 0);
    ExitCriticalSection();
    _padFuncClrInfo(_padInfoDir);
    _padFuncClrInfo(_padInfoDir + 1);
    padCount[0] = padCount[1] = 0;
    _padIntExec = 1;
}

void PADMAIN_STOP_COM(void) {
    EnterCriticalSection();
    ChangeClearRCnt(3, 1);
    SysDeqIntRP(2, &padIntr);
    ExitCriticalSection();
}

int _padInitSioMode(PadPort *p) {
    padSio->ctrl = 0x40;
    padSio->ctrl = 0;
    padSio->mode = 0xD;
    padSio->baud = 0x88;
    setRC2wait(p->unkE8 == 8 ? 0x50 : 0x91);
    padSio->ctrl = _padSioChan ? 0x3003 : 0x1003;
    if (_padFixResult[_padSioChan] >= 0) {
        while (_padFixResult[_padSioChan] > 0) {
            _padFuncRecvAuto(&p->first[--_padFixResult[_padSioChan]]);
        }
        if (_padFixResult[_padSioChan] == 0) {
            _padFixResult[_padSioChan] = -1;
            _padFuncRecvAuto(p);
            _padFuncClrCmdNo(p);
        }
    }
    if (padSio->stat & 0x200) {
        padSio->ctrl |= 0x10;
        if (padSio->stat & 0x200) {
            while (!chkRC2wait()) {
            }
            padSio->data = 1;
#if VERSION >= 44
            setRC2wait(2000);
#else
            setRC2wait(100);
#endif
            if (!_padClrIntSio0()) {
                return 0;
            }
            _padWaitRXready();
            padSio->data;
            setRC2wait(430);
            while (!(*padIStat & 0x80)) {
                if (chkRC2wait()) {
                    return 0;
                }
            }
            padSio->data = 0x42;
            setRC2wait(60);
            if (!_padClrIntSio0()) {
                return 0;
            }
            _padWaitRXready();
            padSio->data;
            setRC2wait(430);
            while (!(*padIStat & 0x80)) {
                if (chkRC2wait()) {
                    return 0;
                }
            }
            padSio->data = 1;
            setRC2wait(60);
            if (!_padClrIntSio0()) {
                return 0;
            }
            _padWaitRXready();
            padSio->data;
            return 0;
        }
        *padIStat = ~0x80;
    }
    if (p->unk50 != 0 && p->cmd != 0) {
        return 0;
    }
    return 1;
}

static void padSioPort(PadPort *p) {
    long r = padIntFunc[_padSioState++](p);

    if (r >= 0) {
        if (_padSioState != 0) {
#if VERSION >= 44
            if (_padSioState != 3 || *p->rx != 0x80)
#endif
            {
                setRC2wait(60);
                if (!_padClrIntSio0()) {
                    _padFuncNextPort(-3);
                }
            }
        }
        if (_padSioState >= 5) {
            _padSioState--;
        }
    } else {
        _padFuncNextPort(r);
    }
}

int _padSioRW(PadPort *p, int data) {
    int rx;
    int baud;
    int id;

    if (data < 0) {
        rx = padSio->data;
        p->unk44 = 0xFF;
        p->unk45 = 1;
        *p->unk40 = ~data;
        while (!(padSio->stat & 1)) {
        }
        while (!chkRC2wait()) {
        }
        padSio->data = ~data;
    } else {
        baud = 0x88;
        id = *p->rx;
        if ((id >> 4) == 8 && p->unk44 >= 9) {
            baud = 0x22;
        }
        _waitTime = 430;
        _startTime = *RC2_COUNT;
        while (!(padSio->stat & 2)) {
        }
        rx = padSio->data;
        padSio->baud = baud;
        while (!(*padIStat & 0x80)) {
            if (chkRC2wait()) {
                return -20;
            }
        }
        padSio->data = data;
#if VERSION >= 44
        if (baud == 0x22) {
            volatile u_long *irq = padIStat;
            volatile PadSio *ctl = padSio;

            *irq = ~0x80;
            ctl->ctrl |= 0x10;
        }
#endif
        p->unk45++;
        p->rx[p->unk44] = rx;
        p->unk44++;
    }
    return rx;
}

int _padSioRW2(PadPort *p, int data) {
    int rx;
    int baud;
    int id;
    int pos;
    u_long now;

    baud = 0x88;
    id = *p->rx;
    if ((id >> 4) == 8 && p->unk44 >= 9) {
        baud = 0x22;
    }
    while (!(padSio->stat & 2)) {
    }
    setRC2wait(400);
    rx = padSio->data;
    if (p->unk44 != 0 || (rx >> 4) != 8) {
        /* A loop (once): the original's registers come out so (found by the
         * permuter); the baud's s1, the byte read's s2. */
        do {
            padSio->baud = baud;
        } while (0);
    } else {
        padSio->baud = 0x22;
    }
    while (!(*padIStat & 0x80)) {
        now = *RC2_COUNT;
        if (now < _startTime) {
            if (*RC2_TARGET != 0) {
                now += *RC2_TARGET;
            } else {
                now += 0x10000;
            }
        }
        if (*RC2_MODE & 0x200) {
            if (now - _startTime >= _waitTime) {
                return -2;
            }
        } else if ((now - _startTime) >> 3 >= _waitTime) {
            return -2;
        }
    }
    if (p->unkE8 != 8 && _padSioState == 2) {
        setRC2wait(60);
        while (!chkRC2wait()) {
        }
    }
    padSio->data = data;
#if VERSION >= 44
    if (_padSioState == 3 && rx == 0x80) {
        volatile u_long *irq = padIStat;
        volatile PadSio *ctl = padSio;

        *irq = ~0x80;
        ctl->ctrl |= 0x10;
    }
#endif
    pos = p->unk44;
    p->unk45++;
    if (pos != 0xFF) {
        p->rx[p->unk44] = rx;
    }
    p->unk44++;
    return rx;
}

int _padClrIntSio0(void) {
    volatile u_long *irq = padIStat;
    volatile PadSio *sio = padSio;

    *irq = ~0x80;
    if (sio->stat & 0x80) {
        do {
            if (chkRC2wait()) {
                return 0;
            }
        } while (padSio->stat & 0x80);
    }
    padSio->ctrl |= 0x10;
    return 1;
}

void _padWaitRXready(void) {
    while (!(padSio->stat & 2)) {
    }
}

#ifdef PADMAIN_TEXT_PAD
SDK_PAD(".text", PADMAIN_TEXT_PAD);
#endif
SDK_PAD(".data", 12);
