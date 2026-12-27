#include "common.h"
#include "match.h"
#include "input.h"
#include "langimg/bike.h"
#include "langimg/race.h"
#include "langimg/rumble.h"

/* The game's code built with GCC 2.91.66, -G0: the pads' vibration (rumble.h). One original
 * file (docs/source_files.md). (docs/matching/issue-45-langimg-chunk44.md) */

// rumble.h's gRumbleOn and gRumbleStep read as arrays: their addresses built apart, as the
// original's (as words, the functions' registers change)
extern "C" int gRumbleOnArr[] asm("gRumbleOn");
extern "C" int gRumbleStepArr[] asm("gRumbleStep");

Rumble *RumbleInit(Rumble *p) {
    int i;

    gRumbleStepArr[0] = 0;
    for (i = 0; i < 2; i++) {
        gRumbleEnabled[i] = 1;
    }
    gRumbleOnArr[0] = 0;
    RumbleReset(p);
    return p;
}

void RumbleReset(Rumble *p) {
    int i;

    for (i = 0; i < 2; i++) {
        gRumblePattern[i] = 0;
        p->m_since[i] = 0x4B;
        p->m_fade[i] = 6;
    }
}

void RumbleStop(Rumble *p) {
    int i;

    gRumbleOnArr[0] = 0;
    for (i = 0; i < 2; i++) {
        gRumbleEnabled[i] = 0;
        func_800B031C(i, 0);
    }
}

/* Each frame (a callback): each channel that's on gets its pattern's step from gRumblePatterns, or 0
 * while they're off; the step counts to 8. */
void RumbleVSync(void) {
    int i;
    int on = gRumbleOnArr[0];

    for (i = 0; i < 2; i++) {
        if (on) {
            if (gRumbleEnabled[i]) {
                func_800B031C(i, gRumblePatterns[gRumblePattern[i]][gRumbleStepArr[0]] |
                                     (gRumbleStrength[i] << 8));
            }
        } else if (gRumbleEnabled[i]) {
            func_800B031C(i, 0);
        }
    }
    gRumbleStepArr[0] = (gRumbleStepArr[0] + 1) & 7;
}

/* Player i's pad vibration picked each frame, while it's on: its pattern (gRumblePattern) and
 * strength (gRumbleStrength) from the bike's speed, a jump, a landing and a crash; st holds two
 * counters per player (st->m_since[i] up to 75, st->m_fade[i]). */
void RumbleUpdate(Rumble *st, int i, RaceEntry *e) {
    int lvl = 0xFF;
    int any;
    CobjetMotoHumain *b;

    if (!gRumbleEnabled[i]) {
        return;
    }
    any = 0;
    if (!e->m_189) {
        st->m_since[i] = 75;
        gRumblePattern[i] = 0;
        gRumbleStrength[i] = 0;
    }
    if (e->m_189 && st->m_since[i] == 75) {
        any = 1;
        lvl = 0x6F;
        gRumblePattern[i] = 5;
        st->m_since[i] = 0;
    }
    b = (CobjetMotoHumain *)e->m_bike;
    if (MotoOffRoad(b)) {
        if (b->m_10C > 0x5000) {
            gRumblePattern[i] = b->m_10C / 81920 + 1;
            gRumblePattern[i] = gRumblePattern[i] < 0   ? 0
                                : gRumblePattern[i] > 6 ? 6
                                                        : gRumblePattern[i];
            any = 1;
        } else {
            gRumblePattern[i] = 0;
            any = 0;
        }
    }
    if (b->m_5B && st->m_since[i] == 75) {
        gRumblePattern[i] = 3;
        any = 1;
        st->m_fade[i] = 2;
        gRumbleStrength[i] = lvl;
    }
    if (st->m_fade[i] < 5 && st->m_since[i] == 75) {
        gRumblePattern[i] = 5;
        gRumbleStrength[i] = lvl - st->m_fade[i] * 2;
        st->m_fade[i]++;
        any = 1;
    }
    if (st->m_since[i] < 75) {
        // Read through a pointer to the entry's 0x190, as the original does (read from e, the
        // loads take other registers)
        struct Shake44 {
            u8 m_00[0xC2];
            s8 m_hard; // 0x252: a hard knock
            s8 m_long; // a long one
        } *q = (Shake44 *)((u8 *)e + 0x190);

        if (q->m_long) {
            gRumblePattern[i] = 6;
            st->m_fade[i] = 3;
        } else if (st->m_fade[i] <= 0) {
            gRumblePattern[i] = 0;
        }
        if (q->m_hard) {
            gRumbleStrength[i] = 0x40;
        } else {
            gRumbleStrength[i] = 0x10;
        }
        st->m_since[i]++;
        any = 1;
        if (--gRumblePattern[i] <= 0) {
            gRumblePattern[i] = 0;
        }
        if (st->m_since[i] == 75) {
            st->m_fade[i] = 0;
        }
    }
    if (!any) {
        gRumblePattern[i] = 0;
    }
}

/* The rumble's file is built with -G0, as the original was: no $gp in its
 * code, its initialized data in .data before the libraries' (0x800B8788),
 * its uninitialized globals in .bss (0x800D11A8; docs/data_map.md, ".bss"). */
extern "C" {
int gRumblePatterns_def[7][8] asm("gRumblePatterns") = {
    {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 1, 0}, {0, 1, 1, 0, 0, 1, 0, 0},
    {0, 1, 0, 0, 0, 1, 0, 1}, {1, 1, 0, 1, 0, 1, 0, 1}, {0, 1, 1, 1, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
};
int gRumbleStrength[2];
int gRumbleOn;
int gRumbleEnabled[2];
int gRumblePattern[2];
int gRumbleStep;
// Nothing reads it: it pads this file's .bss to 8, where chunk_46's gSndWorld
// starts (ASPSX aligned it; ld can't: docs/data_map.md, ".bss")
int D_800D11CC;
}
// gRumbleEnabled[1], as chunk_38 reads it
__asm__(".globl D_800D11BC");
SECOND_NAME("D_800D11BC", "gRumbleEnabled + 4");
