/* libpad PADENTRY: the pads' queries and settings by port (PadGetState,
 * PadInfoMode, PadInfoAct, PadSetActAlign, PadSetMainMode, PadSetAct). The
 * executables have the release's from PadGetState on (the boot executable
 * without it: its PadGetState is 4.7's PDENT2, pdent2.c). Each looks the
 * port's record up through a pointer of libpad's data, which the module
 * that includes this names (PADENTRY_PORT), with libpad's _padSetAct
 * (PADENTRY_SETACT).
 *
 * psy-q-decomp has no libpad: written here from 4.3's PADENTRY.OBJ, in the
 * style of dcb_decomp's 4.7 libpad (its PadGetState, libpad_pdent2.c, MIT,
 * lib/psyq/LICENSES/dcb_decomp.txt). */

#include "psyq.h"
#include "sdkpad.h"

typedef struct PadPort {
    u_short *modes; /* 0x00: the modes' IDs */
    u_char *acts;   /* 0x04: the actuators' info, 5 bytes each */
    u_char unk8[8];
    struct PadPort *unk10;
    u_char unk14[0x1C];
    u_char *unk30;
    u_long unk34; /* its high half: the commands in progress */
    u_char unk38;
    u_char unk39[0x10];
    u_char state; /* 0x49 */
    u_char unk4A[2];
    long unk4C;
    u_char unk50[0x93];
    u_char nModes; /* 0xE3 */
    u_char unkE4;
    u_char unkE5;
    u_short unkE6;
    u_char unkE8;
    u_char nActs; /* 0xE9 */
} PadPort;

extern PadPort *(*PADENTRY_PORT)(int);
int _padSetActAlign(PadPort *p, u_char *data);
int _padSetMainMode(PadPort *p, int offs, int lock);
int PADENTRY_SETACT(PadPort *p, u_char *data, int len);

#ifndef PADENTRY_NO_GETSTATE
int PadGetState(int port) {
    PadPort *p = PADENTRY_PORT(port);

    if ((p->unk34 & 0xFFFF0000) == 0 && (p == p->unk10 || p->unk38 == 0) && *p->unk30 == 0) {
        return p->state;
    }
    switch (p->state) {
    case 2:
        return 1;
    case 3:
        return 1;
    case 6:
        return 4;
    }
    return p->state;
}
#endif

int PadInfoMode(int port, int term, int offs) {
    PadPort *p = PADENTRY_PORT(port);

    switch (term) {
    case 1:
        return p->unkE8;
    case 2:
        return p->unkE6;
    case 3:
        return p->unkE4;
    case 4:
        if (offs < 0) {
            return p->nModes;
        }
        if (offs < p->nModes) {
            return p->modes[offs];
        }
        return 0;
    case 100:
        return p->unk4C;
    }
    return 0;
}

int PadInfoAct(int port, int actno, int term) {
    PadPort *p = PADENTRY_PORT(port);
    u_char *a;

    if (actno < 0) {
        return p->nActs;
    }
    if (actno < p->nActs) {
        a = &p->acts[actno * 5];
        switch (term) {
        case 1:
            return a[0];
        case 2:
            return a[1];
        case 3:
            return a[2];
        case 4:
            return a[3];
        case 5:
            return a[4];
        }
    }
    return 0;
}

int PadSetActAlign(int port, u_char *data) {
    return _padSetActAlign(PADENTRY_PORT(port), data);
}

int PadSetMainMode(int port, int offs, int lock) {
    return _padSetMainMode(PADENTRY_PORT(port), (u_char)offs, (u_char)lock);
}

int PadSetAct(int port, u_char *data, int len) {
    return PADENTRY_SETACT(PADENTRY_PORT(port), data, len);
}

/* The release's padding: its .rodata (PadInfoAct's jump table) to 16 bytes,
 * its .text to where the release's offsets put it (PADENTRY_TEXT_PAD: the
 * executables lack its first functions, and the boot executable PadGetState). */
SDK_PAD(".text", PADENTRY_TEXT_PAD);
SDK_PAD(".rodata", 12);
