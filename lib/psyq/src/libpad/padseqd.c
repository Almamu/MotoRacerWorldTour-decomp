/* libpad PADSEQD: the sequence a port's controller is set up with
 * (_padInitDirSeq puts its functions in PADMAIN's pointers): the command
 * each exchange sends, what's done with the answer, whether the setup is
 * over, and _dirFailAuto, a failed exchange's count and retries.
 *
 * psy-q-decomp has no libpad: written here from 4.3's PADSEQD.OBJ and 4.4's
 * (VERSION), with dcb_decomp's 4.7 libpad (libpad_pddirres.c, MIT,
 * lib/psyq/LICENSES/dcb_decomp.txt) as a guide. */

#include "libpad.h"

void _padCmdParaMode(PadPort *p, int param);
void _padSendAtLoadInfo(PadPort *p);
int _padRecvAtLoadInfo(PadPort *p);

extern int (*_padFuncSendAuto)(PadPort *p);
extern int (*_padFuncChkEng)(PadPort *p);
extern void (*_padFuncRecvAuto)(PadPort *p);
extern void (*_padFuncClrInfo)(PadPort *p);

static int padSendAuto(PadPort *p);
static void padRecvAuto(PadPort *p);
static int padChkEng(PadPort *p);

void _padInitDirSeq(void) {
    _padFuncSendAuto = padSendAuto;
    _padFuncChkEng = padChkEng;
    _padFuncRecvAuto = padRecvAuto;
}

static int padSendAuto(PadPort *p) {
    if (*p->rx == 0xF3) {
        if (p->unkE8 == 0) {
            _padCmdParaMode(p, 0);
            return 0;
        }
#if VERSION >= 44
        if (p->seq == 0xFF) {
            _padCmdParaMode(p, 0);
            return 0;
        }
#endif
        if (p->state == 2) {
            _padFuncClrInfo(p);
        }
    }
    switch (p->seq) {
    case 0:
        break;
    case 1:
        _padCmdParaMode(p, 1);
        break;
    case 0xFE:
        _padCmdParaMode(p, 0);
        break;
    case 0xFF:
        break;
    default:
        if (p->send != NULL) {
            p->send(p);
        } else {
            _padSendAtLoadInfo(p);
        }
        break;
    }
    return 0;
}

static void padRecvAuto(PadPort *p) {
    int old;
    int i;
#if VERSION >= 44
    u_char id;
    u_char st;

    id = *p->rx;
    if (!(id & 0xF0)) {
        p->unk30[0] = 0xFF;
        p->unk30[1] = 0;
        p->unkE8 = 0;
        p->unk35 = 0;
        _padFuncClrInfo(p);
        return;
    }
    old = p->unkE8;
    p->unkE8 = id >> 4;
#else
    old = p->unkE8;
    p->unkE8 = *p->rx >> 4;
#endif
    if (p->unkE8 == 0xF) {
        p->unkE8 = old;
    } else {
        p->unk30[0] = 0;
        p->unk30[1] = p->rx[0];
#if VERSION >= 44
        p->unk35 = p->unk44;
#endif
        for (i = 2; i < p->unk44; i++) {
            p->unk30[i] = p->rx[i];
        }
    }
#if VERSION >= 44
    if ((p->rx[1] == 0 && (p->seq != 1 || p->send != NULL) && p->unk50 == 0) || p->unkE8 != old) {
        _padFuncClrInfo(p);
    }
    st = p->seq;
    p->unk4A[0] = 0;
    if (st == 0xFF) {
        return;
    }
    if (st != 0 && p->cmd == 0) {
        return;
    }
    if ((u_char)(st - 2) < 0xFC && *p->rx != 0xF3) {
        _padFuncClrInfo(p);
        return;
    }
#else
    if ((p->rx[1] == 0 && (p->seq != 1 || p->send != NULL) && p->unk50 == 0) ||
        (!padChkEng(p) && p->prevCmd == 0 && p->unk4A[0] == 0 && p->unkE8 != old)) {
        _padFuncClrInfo(p);
    }
    p->unk4A[0] = 0;
    if (p->seq == 0xFF) {
        return;
    }
    if ((u_char)(p->seq - 2) < 0xFC && *p->rx != 0xF3) {
        _padFuncClrInfo(p);
    }
    if (p->seq != 0 && p->cmd == 0) {
        return;
    }
#endif
    switch (p->seq) {
    case 0:
        p->state = 1;
        p->seq++;
        break;
    case 1:
        p->count = 0;
        p->seq++;
        break;
    case 0xFE:
        p->seq = 0xFF;
        break;
    default:
        if (p->recv != NULL) {
            p->seq += p->recv(p);
        } else {
            p->seq += _padRecvAtLoadInfo(p);
        }
        break;
    }
}

/* A failed exchange's retries before the setup starts again. */
#if VERSION >= 44
#define DIR_RETRY_ID 11
#define DIR_RETRY 11
#else
#define DIR_RETRY_ID 2
#define DIR_RETRY 4
#endif

void _dirFailAuto(PadPort *p, long r) {
    p->unk4C++;
    switch (p->seq) {
    case 0:
        break;
    case 1:
        if (p->unk4A[0] < DIR_RETRY_ID) {
            p->unk4A[0]++;
            return;
        }
        p->state = 2;
        p->seq = 0xFF;
        return;
    default:
        if (p->unk4A[0] < DIR_RETRY) {
            p->unk4A[0]++;
            return;
        }
        if (p->state != 0) {
            _padFuncClrInfo(p);
        }
        break;
    }
    if (*p->rx != 0xF3) {
        p->unk30[0] = 0xFF;
        p->unk30[1] = 0;
        p->unkE8 = 0;
#if VERSION >= 44
        p->unk35 = 0;
#endif
    }
}

static int padChkEng(PadPort *p) {
    if (p->unkE6 == 0 || p->seq != 0xFF) {
        return 1;
    }
    return 0;
}
