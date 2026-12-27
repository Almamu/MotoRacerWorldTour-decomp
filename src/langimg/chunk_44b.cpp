#include "common.h"
#include "langimg/font.h"
#include "gte.h"
#include "mulshift.h"
#include "match.h"
#include "langimg/motor.h"
#include "langimg/display.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/bike.h"
#include "langimg/hud.h"
#include "langimg/rumble.h"

/* (docs/matching/issue-45-langimg-chunk44.md) */

extern "C" {
void __builtin_delete(void *p);
void __builtin_vec_delete(void *p);

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_44(int a, short *v);
void func_800B031C(int a, int b);
void *__builtin_vec_new(unsigned int n);
void *memset(void *p, int c, unsigned int n);

extern u8 D_800C885C, D_800C885D;
extern int D_800C8860;
extern int D_800CC030[];
int func_80077BE4(int a, int b, int c, int d);

void func_80079AE4(void *m, int scale);
struct Shk44 {
    u8 m_00[0xC2];
    s8 m_C2; // a strong shake
    s8 m_C3; // a long one
};
// A player's racer as the pad's vibration reads it
struct Ply44 {
    u8 m_00[0x30];
    CobjetMotoHumain *m_30;
    u8 m_34[0x155];
    s8 m_189; // racing
    u8 m_18A[0x6];
    Shk44 m_190;
};
int MotoOffRoad(CobjetMotoHumain *b);
// ui.h's ADD_PRIM_E: links packet p in at ordering table entry ot (lwl/swl on the links' 3
// bytes), as a statement expression (HudFeedDraw's link registers need it)
#define ADD_PRIM44_E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
}

extern "C" {
// A short vector (SVECTOR)
struct SVec44 {
    short x, y, z, pad;
};
// What a bike's owner turns (its m_330)
struct Turn44 {
    u8 m_00[0x94];
    SVec44 m_94;
};
// A bike's owner: its kind in bits 1-5 of the first word
struct BOwn44 {
    int m_00;
    u8 m_04[0x32C];
    Turn44 *m_330;
};
struct BLnk44;
// The bike as the lean pass reads it
struct Bk44 {
    u8 m_00[0x54];
    BOwn44 *m_54;
    u8 m_58[0x7C];
    int m_D4; // the lean, with its rate at 0xD8
    int m_D8;
    u8 m_DC[0x71];
    s8 m_14D; // set: skipped
    u8 m_14E[0xA];
    s8 m_158; // on the ground
    u8 m_159[0x5B];
    BLnk44 *m_1B4;
    u8 m_1B8[0xC0];
    int m_278; // its speed
    u8 m_27C[0x24];
    int m_2A0;
    u8 m_2A4[0x44];
    int m_2E8;
    u8 m_2EC[8];
    int m_2F4;
    u8 m_2F8[0x60];
    int m_358;
    u8 m_35C[0x94];
    int m_3F0; // its state
    int m_3F4, m_3F8;
    u8 m_3FC[0x24];
    int m_420;
    u8 m_424[0x10];
    int m_434;
    u8 m_438[0x1C];
    int m_454;
};
// The next bike in the ring
struct BLnk44 {
    u8 m_00[0x30];
    Bk44 *m_30;
};
int func_80063428(Bk44 *b);
void func_80063434(Bk44 *b, int v);
int func_8006343C(Bk44 *b);
void func_80063448(Bk44 *b, int v);
void func_800692EC(Bk44 *b);
}

// The getter's call through Get44 sets its argument before the sum and the halving, as the
// original; called directly, the move comes out last before the jal.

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

// The racer as the vibration reads it (a cast at each use: a local copy takes other registers)
#define PLY44(e) ((Ply44 *)(e))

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
    if (!PLY44(e)->m_189) {
        st->m_since[i] = 75;
        gRumblePattern[i] = 0;
        gRumbleStrength[i] = 0;
    }
    if (PLY44(e)->m_189 && st->m_since[i] == 75) {
        any = 1;
        lvl = 0x6F;
        gRumblePattern[i] = 5;
        st->m_since[i] = 0;
    }
    b = PLY44(e)->m_30;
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
        Shk44 *q = &PLY44(e)->m_190;

        if (q->m_C3) {
            gRumblePattern[i] = 6;
            st->m_fade[i] = 3;
        } else if (st->m_fade[i] <= 0) {
            gRumblePattern[i] = 0;
        }
        if (q->m_C2) {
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
