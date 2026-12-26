/* libapi COUNTER.OBJ (the root counters), as the boot executable has it:
 * SetRCnt and ResetRCnt. No SDK release has this build of it.
 *
 * Adapted from psy-q-decomp's src/api/counter.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the timers' pointer is
 * the executable's data (D_801C0978); this build has no GetRCnt, StartRCnt
 * or StopRCnt. */

#include "psyq.h"

/* A root counter's registers (0x1F801100 + 0x10 * n) */
typedef struct {
    u_short count;
    short pad2;
    short mode;
    short pad6;
    short target;
    short padA;
    long padC;
} RCntRegs;

extern volatile RCntRegs *D_801C0978; /* the root counters: 0x1F801100 */

long SetRCnt(long spec, short target, long mode) {
    int i = spec & 0xFFFF;
    int final_mode = 0x48;

    if (i >= 3) {
        return 0;
    }
    D_801C0978[i].mode = 0;
    D_801C0978[i].target = target;

    if (i < 2u) {
        if (mode & 0x10) {
            final_mode = 0x49;
        }
        if (!(mode & 1)) {
            final_mode |= 0x100;
        }
    } else if (i == 2u) {
        if (!(mode & 1)) {
            final_mode = 0x248;
        }
    }
    if (mode & 0x1000) {
        final_mode |= 0x10;
    }

    D_801C0978[i].mode = final_mode;
    return 1;
}

/* ResetRCnt */
long func_8014ACF8(long spec) {
    int i = spec & 0xFFFF;

    if (i >= 3) {
        return 0;
    }
    D_801C0978[i].count = 0;
    return 1;
}

PSYQ_MODULE_PAD();
