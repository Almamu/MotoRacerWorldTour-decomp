/* libapi COUNTER: the root counters (SetRCnt, GetRCnt, StartRCnt, StopRCnt,
 * ResetRCnt) and the hardware's addresses and interrupt masks (.data).
 * COUNTER_LINKED_ONLY leaves SetRCnt and ResetRCnt, all the boot executable
 * has of its code (its data is all there).
 *
 * Adapted from psy-q-decomp's src/api/counter.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the counter's padding as
 * named fields (cc1 2.7.2 gives the unnamed bit-fields 14 bytes, not 16),
 * casts for the addresses, COUNTER_LINKED_ONLY. */

#include "../types.h"

typedef struct {
    u16 rootCounter;
    s16 unk2;
    s16 mode;
    s16 unk6;
    s16 target;
    s16 unkA;
    s32 unkC;
} Counter;

// https://psx-spx.consoledev.net/timers/
static volatile s32 *intc __attribute__((unused)) = (s32 *)0x1F801070;

static volatile Counter *timer = (Counter *)0x1F801100;

static volatile s32 rcntmask[4] __attribute__((unused)) = {0x00000010, 0x00000020, 0x00000040, 0x00000001};

s32 SetRCnt(s32 spec, s16 target, s32 flags) {
    s32 i = spec & 0xFFFF;
    s32 final_mode = 0x48;
    if (i >= 3) {
        return 0;
    }
    timer[i].mode = 0;
    timer[i].target = target;

    if ((u32)i < 2u) {
        if (flags & 0x10) {
            final_mode = 0x49;
        }
        if (!(flags & 1)) {
            final_mode |= 0x100;
        }
    } else if (i == 2u) { // nb: `else` is redundant here
        if (!(flags & 1)) {
            final_mode = 0x248;
        }
    }
    if ((flags & 0x1000) != 0) {
        final_mode |= 0x10;
    }

    timer[i].mode = final_mode;
    return 1;
}

#ifndef COUNTER_LINKED_ONLY
long GetRCnt(long spec) {
    s32 i = spec & 0xFFFF;
    if (i >= 3) {
        return 0;
    }
    return timer[i].rootCounter;
}

s32 StartRCnt(s32 spec) {
    s32 i = spec & 0xFFFF;
    long *mask = rcntmask;
    intc[1] |= mask[i];
    return i < 3;
}

long StopRCnt(long spec) {
    s32 i = spec & 0xFFFF;
    long *mask = rcntmask;
    intc[1] &= ~mask[i];
    return 1;
}
#endif

long ResetRCnt(long spec) {
    s32 i = spec & 0xFFFF;
    if (i >= 3) {
        return 0;
    }
    timer[i].rootCounter = 0;
    return 1;
}
