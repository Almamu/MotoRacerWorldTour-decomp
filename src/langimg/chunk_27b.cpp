#include "common.h"
#include "langimg/chunk27.h"

/* The game's code built with GCC 2.91.66, unsplit addresses: chunk_27 cut at
 * CModuleMr3Attach (docs/matching/issue-28-langimg-chunk27.md). */

// a / b, for constants the original divides at run time
static inline int Ratio27(int a, int b) {
    return a / b;
}

/* The race set up on its stage: the tiles' ids, the voices' banks, the
 * racers' lights and the cameras' fog. */
// Matched in group 3ai by the cut: with the address of gFrustum as one `la` (unsplit
// addresses) the rest of group 2o's C was the original's (19 aligned with split addresses).
// Written in full, the calls and their arguments as the original's. Group 2o (116 to 56 aligned): `&o->m_BC` in a local (`bc`, the original's $fp) read in both loops, and the tiles' loop counted by a variable of its own (`n`), give the original's frame and spills (p, r and s); each id's base and constant summed in a local first (`b = m_04 + 2`, then `i * m_08 + b`), the five stored in the original's order; the fog's stage index read before the table, and its scaling as `fog <<= 13; fog /= 360;`. The ids' loop takes the grid as `&p->m_30` in its body: loop.c hoists it and CSE makes it a copy of g ($a1), so g itself is allocated late ($s7), as the original (19 aligned). Left: the first light's block has run and c in each other's registers ($a3/$t0; local-alloc ties them at the same priority), and its argument stores scheduled otherwise.
int CModuleMr3Attach(CModuleMr3 *o, int f) {
    int r = 0;
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);
    int k;

    if (f) {
        k = 0;
        if (o->m_race->m_00 & 0xA8) {
            k = 3;
            if (!D_800D49A4) {
                k = 2;
            }
        }
    } else {
        k = p->m_screens.m_layout;
    }
    if (CModuleKeepSetLayout(o, 1, k, 0, 1, 0x16, 0x10)) {
        ScreenList *g = &p->m_screens;
        int s = g->m_layout;
        int *bc = o->m_BC;
        int i, n;

        for (i = 0; i < 2; i++) {
            ScreenList *h = &p->m_screens;

            o->m_CC[i] = i * h->m_rowLen + h->m_04;
            {
                int b = h->m_04 + 2;

                o->m_D4[i] = i * h->m_rowLen + b;
            }
            {
                int b = h->m_04 + 3;

                o->m_C4[i] = i * h->m_rowLen + b;
            }
            {
                int b = h->m_04 + 6;

                o->m_DC[i] = i * h->m_rowLen + b;
            }
            {
                int b = h->m_04 + 7;

                bc[i] = i * h->m_rowLen + b;
            }
        }
        o->m_310[0] = HudFeedInit(__builtin_new(0x20));
        HudFeedAlloc(o->m_310[0], 0x20);
        HudFeedSetScreen(o->m_310[0], o->m_D4[0]);
        if (o->m_race->m_00 & 0xA8) {
            o->m_310[1] = HudFeedInit(__builtin_new(0x20));
            HudFeedAlloc(o->m_310[1], 0x20);
            HudFeedSetScreen(o->m_310[1], o->m_D4[1]);
        }
        D_800C9D74 = !D_800D49A0;
        for (n = 0; n < g->m_rows; n++) {
            CameraLens *t = &ScreenListGet(g, bc[n])->m_lens;

            if (D_800C9D74) {
                t->m_44 = Ratio27(0x30000, 36);
            } else {
                t->m_44 = Ratio27(0xC000, 12);
            }
        }
        {
            Race *run = o->m_race;
            World *c = o->m_world;

            FrustumSetup(&gFrustum, c->m_mesh->m_04, c->m_width * c->m_height, run->m_10->m_4EC[s],
                         run->m_10->m_4FC[s], run->m_10->m_50C[s], run->m_10->m_51C[s],
                         run->m_10->m_530, (int)c->m_rows, c->m_width, c->m_height);
        }
        for (i = 1; i >= 0; i--) {
            Race *run = o->m_race;

            FrustumSetup(&o->m_49C[i], 0, 0, run->m_10->m_4EC[s], run->m_10->m_4FC[s],
                         run->m_10->m_50C[s], run->m_10->m_51C[s], run->m_10->m_530,
                         (int)o->m_world->m_rows, o->m_world->m_width, o->m_world->m_height);
        }
        for (i = 2; i >= 0; i--) {
            FrustumSetup(&o->m_7A4[i], 0, 0, 400, 400, 0, 80, 0, 0, 0, 0);
        }
        func_80087900((struct Set27 *)o->m_78, o->m_race->m_10->m_4EC[s], o->m_race->m_10->m_4E8);
        if (p->m_08 == 6) {
            DisplaySetVSyncHook(DisplayTableGetDisplay(&gDisplayTable, o->m_display),
                                (VSyncHook)RumbleVSync, 0);
            r = 1;
            RumbleReset(&o->m_rumble);
        }
        {
            int k = DisplayTableGetDisplay(&gDisplayTable, o->m_display)->m_screens.m_layout;
            int fog = o->m_race->m_10->m_51C[k];
            Screen *t = ScreenListGet(&gDisplay->m_screens, o->m_BC[0]);

            fog <<= 13;
            fog /= 360;
            BackdropSetView(o->m_C60, 0, t, fog);
            if (o->m_race->m_00 & 0xA8) {
                BackdropSetView(o->m_C60, 1, ScreenListGet(&gDisplay->m_screens, o->m_BC[1]), fog);
            }
        }
        func_8008264C();
    }
    if (!r) {
        VCALL(o, 21);
    }
    return r;
}

/* Three words between chunk_27's data and the colours that start chunk_28's
 * (0x800C5E0C): a word of chunk_28's, the skid marks and the race module
 * (gRace, mr3.h), which most of the game reads. This file's, the only one
 * linked between them? */
int D_800C5E0C_def __asm__("D_800C5E0C") = 0;
int gSkidMarks_def __asm__("gSkidMarks") = 0;
int gRace_def __asm__("gRace") = 0;
