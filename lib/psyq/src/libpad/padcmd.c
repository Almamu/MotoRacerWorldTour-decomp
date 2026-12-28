/* libpad PADCMD: the commands' sequences of the DualShock's setup (reading
 * its modes', actuators' and data blocks' info, PadSetActAlign,
 * PadSetMainMode), each a send and a receive function the port's record
 * points to, and the commands themselves.
 *
 * psy-q-decomp has no libpad: written here from 4.3's PADCMD.OBJ and 4.4's
 * (VERSION), with dcb_decomp's 4.7 libpad (libpad_pdresres_2.c, MIT,
 * lib/psyq/LICENSES/dcb_decomp.txt) as a guide. The executables lack
 * _padSetCmd (PADCMD_NO_SETCMD). The block being read's pointer is the
 * module's .bss. */

#define LIBPAD_RX volatile
#include "libpad.h"
#include "sdkpad.h"

extern int (*_padFuncChkEng)(PadPort *p);
extern void (*_padFuncClrInfo)(PadPort *p);
static u_char *padBlockPtr;

int _padGetActSize(PadPort *p);
int _padLoadActInfo(PadPort *p, u_char *buf);
void _padCmdParaMode(PadPort *p, int param);
static void padCmdQueryModel(PadPort *p);
static void padCmdQueryMode(PadPort *p, int param);
static void padCmdQueryAct(PadPort *p, int param);
static void padCmdQueryComb(PadPort *p, int param);
static void padCmdQueryBlock(PadPort *p);

void _padSetAct(PadPort *p, u_char *data, int len) {
    p->act = data;
    p->actLen = len;
}

#ifndef PADCMD_NO_SETCMD
void _padSetCmd(PadPort *p, int cmd, u_char *data, int len) {
    p->cmd = cmd;
    p->data = data;
    p->len = len;
}
#endif

void _padSendAtLoadInfo(PadPort *p) {
    switch (p->seq) {
    case 2:
        padCmdQueryModel(p);
        break;
    case 3:
        padCmdQueryMode(p, p->curMode);
        break;
    case 4:
        padCmdQueryComb(p, p->count);
        break;
    }
}

#if VERSION >= 44
int _padRecvAtLoadInfo(PadPort *p) {
    switch (p->seq) {
    case 2: {
        u_char *rx = p->rx;

        if (rx[7] != 0) {
            return 0;
        }
        if (p->nModes == rx[3] && p->curMode == rx[4] && p->nActs == rx[5] && p->nBlocks == rx[6]) {
            p->check = 0;
        } else {
            p->check = 0xFFFF;
        }
        p->nModes = p->rx[3];
        p->curMode = p->rx[4];
        p->unkE6 = 0;
        p->nActs = p->rx[5];
        p->nBlocks = p->rx[6];
        p->size = 0;
        if (p->check != 0) {
            return 0;
        }
        p->unkEB = 0;
        break;
    }
    case 3: {
        u_char *rx = p->rx;
        u_short n;

        if (rx[2] != 0 || rx[3] != 0) {
            return 0;
        }
        n = (rx[4] << 8) + rx[5];
        p->unkE6 = n;
        if (p->check != n) {
            p->check = n;
            return 0;
        }
        p->check = 0xFFFF;
        p->unkEB = 0;
        p->count = 0;
        break;
    }
    case 4: {
        u_char *rx = p->rx;

        if (rx[2] != 0 || rx[3] != 0) {
            return 0;
        }
        p->size = (u_short)(p->size + 8) + ((rx[4] + 3) & ~3);
        if (++p->count < p->nBlocks) {
            return 0;
        }
        if (_padGetActSize(p) > 0x80) {
            _padFuncClrInfo(p);
            p->seq = 0xFE;
            p->state = 2;
        } else {
            if (p->check != p->size) {
                p->check = p->size;
                p->count = 0;
                p->size = 0;
                return 0;
            }
            p->check = 0;
            p->unkEB = 0;
            p->seq = 0xFF;
            _padLoadActInfo(p, p->buf);
            p->seq = 2;
        }
        return 0;
    }
    }
    return 1;
}
#else
int _padRecvAtLoadInfo(PadPort *p) {
    u_char *rx;

    switch (p->seq) {
    case 2:
        p->nModes = p->rx[3];
        p->curMode = p->rx[4];
        p->unkE6 = 0;
        p->nActs = p->rx[5];
        p->nBlocks = p->rx[6];
        p->size = 0;
        break;
    case 3:
        rx = p->rx;
        p->unkE6 = (rx[4] << 8) + rx[5];
        p->count = 0;
        break;
    case 4:
        p->size += ((p->rx[4] + 3) & ~3) + 8;
        if (++p->count < p->nBlocks) {
            return 0;
        }
        if (_padGetActSize(p) > 0x80) {
            p->seq = 0xFE;
            p->state = 2;
        } else {
            p->seq = 0xFF;
            _padLoadActInfo(p, p->buf);
            p->seq = 2;
        }
        return 0;
    }
    return 1;
}

#endif

int _padGetActSize(PadPort *p) {
    return (((p->nModes + 1) >> 1) << 2) + (u_short)(((p->nActs * 5 + 3) & ~3) + 4) + p->size;
}

static void padSendLoad(PadPort *p);
static int padRecvLoad(PadPort *p);

int _padLoadActInfo(PadPort *p, u_char *buf) {
    u_char *aligned;
    u_char *mem;

    if (buf == NULL || p->acts != NULL || _padFuncChkEng(p) != 0) {
        return 0;
    }
    p->state = 4;
    aligned = (u_char *)((((long)buf + 3) >> 2) << 2);
    p->modes = (u_short *)(mem = aligned);
    p->seq = 1;
    p->send = padSendLoad;
    p->recv = padRecvLoad;
    p->count = 0;
    mem += ((p->nModes + 1) >> 1) * 4;
    p->acts = mem;
    p->blocks = (PadBlock *)(mem + ((p->nActs * 5 + 3) & ~3));
    return 1;
}

static void padSendLoad(PadPort *p) {
    switch (p->seq) {
    case 2:
        padCmdQueryMode(p, p->count);
        break;
    case 3:
        padCmdQueryAct(p, p->count);
        break;
    case 4:
        if (p->count2 == 0) {
            padCmdQueryComb(p, p->count);
        } else {
            padCmdQueryBlock(p);
        }
        break;
    }
}

#if VERSION >= 44
static int padRecvLoad(PadPort *p) {
    u_char *a;
    PadBlock *b;
    u_char *src;
    int n;
    int b5;

    switch (p->seq) {
    case 2: {
        u_char *rx = p->rx;

        if (rx[2] != 0) {
            return 0;
        }
        if (rx[3] != 0) {
            return 0;
        }
        p->modes[p->count] = (rx[4] << 8) + rx[5];
        if (p->check != p->modes[p->count]) {
            p->check = p->modes[p->count];
            return 0;
        }
        p->check = 0;
        p->unkEB = 0;
        if (++p->count < p->nModes) {
            return 0;
        }
        p->count = 0;
        break;
    }
    case 3: {
        u_char *rx = p->rx;

        if (rx[2] != 0) {
            return 0;
        }
        if (rx[3] != 0) {
            return 0;
        }
        a = &p->acts[p->count * 5];
        if (a[0] == rx[4] && a[1] == (rx[5] & 0x7F) && a[2] == rx[6] && a[3] == rx[7] &&
            a[4] == (b5 = rx[5]) >> 7) {
            p->check = 0;
        } else {
            p->check = 0xFFFF;
        }
        a[0] = p->rx[4];
        a[1] = p->rx[5] & 0x7F;
        a[2] = p->rx[6];
        a[3] = p->rx[7];
        b5 = p->rx[5];
        a[4] = b5 >> 7;
        if (p->check != 0) {
            return 0;
        }
        p->unkEB = 0;
        if (++p->count < p->nActs) {
            return 0;
        }
        p->count = 0;
        p->count2 = 0;
        break;
    }
    case 4: {
        u_char *rx = p->rx;

        if (rx[2] != 0) {
            p->count2 = 0;
            return 0;
        }
        b = &p->blocks[p->count];
        if (p->count2 == 0) {
            b->len = p->count2 = rx[4];
            src = p->rx + 5;
            n = 3;
            if (p->count == 0) {
                padBlockPtr = b->data = (u_char *)&p->blocks[p->nBlocks];
            } else {
                padBlockPtr = b->data = b[-1].data + ((b[-1].len + 3) & ~3);
            }
        } else {
            n = 5;
            src = rx + 3;
        }
        while (n--) {
            if (p->count2 == 0) {
                break;
            }
            if (padBlockPtr >= p->buf + sizeof(p->buf)) {
                p->count = 0;
                p->count2 = 0;
                return 0;
            }
            if (*padBlockPtr != *src) {
                p->check = 0xFFFF;
            }
            *padBlockPtr++ = *src++;
            p->count2--;
        }
        if (p->count2 != 0) {
            return 0;
        }
        if (p->check != 0) {
            p->check = 0;
            p->count2 = 0;
            return 0;
        }
        if (++p->count >= p->nBlocks) {
            p->state = 6;
            p->seq = 0xFE;
            p->unkEB = 0;
            return 0;
        }
        p->count2 = 0;
        p->unkEB = 0;
        return 0;
    }
    }
    return 1;
}
#else
static int padRecvLoad(PadPort *p) {
    u_char *rx;
    u_char *a;
    PadBlock *b;
    u_char *src;
    int n;

    switch (p->seq) {
    case 2:
        rx = p->rx;
        p->modes[p->count] = (rx[4] << 8) + rx[5];
        if (++p->count < p->nModes) {
            return 0;
        }
        p->count = 0;
        break;
    case 3: {
        int b5;

        a = &p->acts[p->count * 5];
        a[0] = p->rx[4];
        a[1] = p->rx[5] & 0x7F;
        a[2] = p->rx[6];
        a[3] = p->rx[7];
        b5 = p->rx[5];
        a[4] = b5 >> 7;
        if (++p->count < p->nActs) {
            return 0;
        }
        p->count = 0;
        p->count2 = 0;
        break;
    }
    case 4:
        b = &p->blocks[p->count];
        if (p->count2 == 0) {
            b->len = p->count2 = p->rx[4];
            n = 3;
            src = p->rx + 5;
            if (p->count == 0) {
                padBlockPtr = b->data = (u_char *)&p->blocks[p->nBlocks];
            } else {
                padBlockPtr = b->data = b[-1].data + ((b[-1].len + 3) & ~3);
            }
        } else {
            src = p->rx + 2;
            n = 6;
        }
        while (n--) {
            if (p->count2 == 0) {
                break;
            }
            *padBlockPtr++ = *src++;
            p->count2--;
        }
        /* The next block's return through the one after the loop (a goto
         * back): a return of its own instead is cross-jumped the other way,
         * and the loop's counter then isn't decremented in the delay slot
         * of the break's branch. */
        if (p->count2 != 0) {
        ret0:
            return 0;
        }
        if (++p->count >= p->nBlocks) {
            p->state = 6;
            p->seq = 0xFE;
            return 0;
        }
        p->count2 = 0;
        goto ret0;
    }
    return 1;
}

#endif

static void padSendAlign(PadPort *p);
static int padRecvAlign(PadPort *p);

int _padSetActAlign(PadPort *p, u_char *data) {
    if (_padFuncChkEng(p) != 0) {
        return 0;
    }
    p->seq = 1;
    p->send = padSendAlign;
    p->align = data;
    p->recv = padRecvAlign;
    return 1;
}

static void padSendAlign(PadPort *p) {
    p->cmd = 0x4D;
    p->len = 6;
    p->data = p->align;
}

static int padRecvAlign(PadPort *p) {
    int i;
    int j;
    int n;
    int need;
    u_char *a;

    for (i = 0; i < p->nActs; i++) {
        a = p->align;
        n = 0;
        for (j = 0; j < 6; j++) {
            if (*a++ == i) {
                n++;
            }
        }
        need = p->acts[i * 5 + 2];
        a = p->align;
        if (need == 0) {
            need = 1;
        }
        for (j = 0; j < 6; j++) {
            if (*a++ == i) {
                if (n < need) {
                    p->alignBuf[j] = 0xFF;
                    n--;
                } else {
                    p->alignBuf[j] = i;
                }
            }
        }
    }
    p->seq = 0xFE;
    return 0;
}

static void padSendMode(PadPort *p);
static int padRecvMode(PadPort *p);

int _padSetMainMode(PadPort *p, u_char mode, u_char lock) {
    if (_padFuncChkEng(p) != 0) {
        return 0;
    }
    p->seq = 1;
    p->send = padSendMode;
    p->recv = padRecvMode;
    p->mode = mode;
    p->lock = lock;
    p->same = mode == p->curMode;
    return 1;
}

static void padSendMode(PadPort *p) {
    switch (p->seq) {
    case 2:
        p->cmd = 0x44;
        p->data = &p->mode;
        p->len = 2;
        break;
    case 3:
        p->cmd = 0x4D;
        p->data = p->alignBuf;
        p->len = 6;
        break;
    }
}

static int padRecvMode(PadPort *p) {
    if (p->same) {
        if (p->seq == 2) {
            return 1;
        }
        p->seq = 0xFE;
    } else {
        _padFuncClrInfo(p);
    }
    return 0;
}

void _padCmdParaMode(PadPort *p, int param) {
    p->cmd = 0x43;
    p->data = &p->param;
    p->param = param;
    p->len = 1;
}

static void padCmdQueryModel(PadPort *p) {
    p->cmd = 0x45;
    p->data = NULL;
    p->len = 0;
}

static void padCmdQueryMode(PadPort *p, int param) {
    p->cmd = 0x4C;
    p->data = &p->param;
    p->param = param;
    p->len = 1;
}

static void padCmdQueryAct(PadPort *p, int param) {
    p->cmd = 0x46;
    p->data = &p->param;
    p->param = param;
    p->len = 1;
}

static void padCmdQueryComb(PadPort *p, int param) {
    p->cmd = 0x47;
    p->data = &p->param;
    p->param = param;
    p->len = 1;
}

static void padCmdQueryBlock(PadPort *p) {
    p->cmd = 0x4B;
    p->data = NULL;
    p->len = 0;
}

#ifdef PADCMD_TEXT_PAD
SDK_PAD(".text", PADCMD_TEXT_PAD);
#endif
