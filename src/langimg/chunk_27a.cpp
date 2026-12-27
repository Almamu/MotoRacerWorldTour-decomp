#include "common.h"

/* CModuleMr3's file (docs/source_files.md), GCC 2.91.66, -G8, split addresses,
 * -fmove-all-movables -fwritable-strings: the race module, its constructor, destructor
 * and its displays' handlers (the old chunk_27a), CModuleMr3Attach (the old chunk_27b)
 * and the old chunk_28's head, to func_80049AE8, its static initializer. */

#include "langimg/chunk27.h"
#include "langimg/memcard.h"
#include "langimg/sdf.h"
#include "langimg/gamestate.h"
#include "langimg/vtable.h"
#include "match.h"
#include "langimg/display.h"
#include "langimg/timer.h"
#include "langimg/frustum.h"
#include "langimg/vrm.h"
#include "langimg/rumble.h"
#include "langimg/racepanel.h"

// memcard.h's gCardSlots as a plain pointer: chunk_27 allocates and frees
// it, and its code differs with the header's array

extern "C" {
// A class with its vtable at 0x34 (chunk_49's), and Cobjet's (at 0x50)
struct Cob27 {
    u8 m_00[0x50];
    VtEntry27 *m_vtable;
    int m_54;
    int m_58;
};
// A record with an 11-byte name at 0x17C
extern int D_800C5A80, D_800C5AC8, D_800C5B10, D_800C5B58; // declared small: one la each
extern int gGameSetups;      // the player's setups (48), declared small: one la
extern int gGameTrackSetups; // the setups by track (11 by 16), declared small
extern int gGameRecords;     // declared small
Cob27 *
CobjetInterfaceInit27(void *p) asm("__15CobjetInterface"); // cobjet.h's, on this chunk's type
void *__builtin_vec_new(unsigned int n);
}

extern "C" {
extern char D_800C5E30[];
extern int D_800C71BC;
void func_800815B0(void *p);
void HudSpriteInit(Mr3Part *p);
void *ReplayInputInit(void *p);
void func_8005F358(void *p);
void *memset(void *p, int c, unsigned int n);
void *__builtin_vec_new(unsigned int n);
}

/* The constructor: chunk_23's, the vtable, its members', then its fields. */
CModuleMr3 *CModuleMr3Init(CModuleMr3 *o) {
    int i;
    int k;

    CModuleKeepInit((CModuleKeep *)o);
    o->m_vtable = gCModuleMr3Vtable;
    RumbleInit(&o->m_rumble);
    {
        Mr3Pair *p = o->m_360;
        int n = 1;

        do {
            p->m_00 = p->m_01 = -1;
            p++;
        } while (--n != -1);
    }
    {
        Frustum *e = o->m_49C;

        i = 1;
        do {
            FrustumInit(e);
            e++;
        } while (--i != -1);
    }
    {
        Frustum *e = o->m_7A4;

        i = 2;
        do {
            FrustumInit(e);
            e++;
        } while (--i != -1);
    }
    func_800815B0(o->m_C30);
    {
        Mr3Part *e = o->m_C74;

        i = 1;
        do {
            HudSpriteInit(e);
            e++;
        } while (--i != -1);
    }
    o->m_kind = 0x10;
    o->m_B8 = 0;
    o->m_35C = 0;
    for (k = 0; k < 2; k++) {
        o->m_400[k] = 0;
        o->m_408[k] = 0;
        o->m_410[k] = 0;
        o->m_3F8[k] = 0x7000;
        o->m_418[k] = 0x15;
        o->m_420[k] = -0x5B;
        o->m_428[k] = -0xFB;
        o->m_430[k] = 4;
        o->m_438[k] = 1;
        o->m_474[k] = 0;
        o->m_43C[k] = 0;
        o->m_444[k] = 0;
        o->m_310[k] = 0;
    }
    o->m_354 = 1;
    o->m_34C = 0;
    o->m_60 = (int)&D_800C71BC;
    o->m_C5C = 0;
    o->m_C60 = 0;
    memset(o->m_F0, 0, 0x200);
    o->m_45C = 0;
    o->m_458 = 0;
    o->m_460 = 0;
    o->m_464 = 0;
    CModuleSetName(o, D_800C5E30);
    o->m_358 = 0;
    o->m_308 = 0;
    o->m_308 = ReplayInputInit(__builtin_new(0x458));
    o->m_3E4 = 0;
    o->m_3E0 = 0;
    o->m_3E8 = 0;
    o->m_3F4 = 0;
    o->m_3EC = 0;
    o->m_37C = 0;
    o->m_AC = 0;
    o->m_394 = 0;
    o->m_2F4 = 0;
    o->m_304 = 0;
    o->m_C68 = 1;
    o->m_450 = 0x1000;
    o->m_454 = 0x1000;
    o->m_390 = 0;
    o->m_384 = 0;
    o->m_388 = 0;
    o->m_38C = 0;
    o->m_398 = 0;
    o->m_3F0 = 0;
    o->m_47C = 0;
    o->m_480 = 0;
    {
        u8 *v = (u8 *)__builtin_vec_new(0x660);
        u8 *q = v;

        i = 1;
        do {
            func_8005F358(q);
            q += 0x330;
        } while (--i != -1);
        o->m_2F0 = v;
    }
    o->m_494 = 0;
    o->m_484 = 0;
    o->m_B0 = 0;
    o->m_B4 = 0;
    o->m_2FC = 0;
    return o;
}

void func_80048CF4(int a, int b, int *p, int v) {
    *p = v;
}

static inline int func_80048CFC_is8(void) {
    return gGameMode == 8;
}

void func_80048CFC(CModuleMr3 *o) {
    if (D_800D5F6C == 0) {
        if (o->m_race->m_1E3C) {
            func_800A0248((RecordTable *)o->m_race->m_1E3C);
        }
        if (func_80048CFC_is8() && D_800D5FC8 == -1) {
            func_80050850(o->m_race, 0);
            GameStateRank((GameState *)&gGameStateSmall);
        }
        if (GameStateRaceDone((GameState *)&gGameStateSmall)) {
            func_8004B900(o, o->m_B8);
        } else {
            func_8004B844(o, o->m_B8);
        }
    } else {
        func_8004B844(o, o->m_B8);
    }
    o->m_348 = 1;
}

/* The destructor: its members' destructors, last first, then chunk_23's. */
/* The destructor: its members' destructors, last first, then chunk_23's. */
void CModuleMr3Delete(CModuleMr3 *o, int f) {
    Frustum *e;

    o->m_vtable = gCModuleMr3Vtable;
    if (o->m_2F0) {
        __builtin_vec_delete(o->m_2F0);
        o->m_2F0 = 0;
    }
    if (o->m_308) {
        ReplayInputDelete(o->m_308, 3);
        o->m_308 = 0;
    }
    func_800816B4(o->m_C30, 2);
    if (o->m_7A4) {
        e = o->m_7A4 + 3;
        while (o->m_7A4 != e) {
            FrustumDelete(--e, 2);
        }
    }
    if (o->m_49C) {
        e = o->m_49C + 2;
        while (o->m_49C != e) {
            FrustumDelete(--e, 2);
        }
    }
    CModuleDelete(o, f);
}

/* Each frustum given its screen's lens: the players', the race's, then the others'. */
int CModuleMr3DisplayOn(CModuleMr3 *o) {
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);
    int r = VCALL1(o, 20, 1);

    if (r) {
        int n = 1;
        int i;
        Screen *t;

        if (o->m_race->m_00 & 0xA8) {
            n = 2;
        }
        i = n - 1;
        do {
            t = (Screen *)VCALLD1(p, 14, o->m_BC[i]);
            FrustumSetLens(&o->m_49C[i], &t->m_lens);
            t->m_F0 = o->m_450;
            t->m_F4 = o->m_454;
            t->m_camera = (Camera *)o->m_43C[i];
            i--;
        } while (i >= 0);
        FrustumSetLens(&gFrustum, &ScreenListGet(&p->m_screens, o->m_BC[0])->m_lens);
        for (i = 2; i >= 0; i--) {
            if (i < n || i == 2) {
                if (i == 2) {
                    t = (Screen *)VCALLD1(p, 14, 2);
                } else {
                    t = (Screen *)VCALLD1(p, 14, o->m_C4[i]);
                }
                FrustumSetLens(&o->m_7A4[i], &t->m_lens);
                t->m_camera = (Camera *)o->m_444[i];
            }
        }
    }
    return r;
}

int CModuleMr3DisplayOff(CModuleMr3 *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = CModuleDisplayOff(o) != 0;
    }
    return r;
}

/* The old chunk_27b: chunk_27 cut at CModuleMr3Attach
 * (docs/matching/issue-28-langimg-chunk27.md). */

// a / b, for constants the original divides at run time
static inline int Ratio27(int a, int b) {
    return a / b;
}

/* The race set up on its stage: the tiles' ids, the voices' banks, the
 * racers' lights and the cameras' fog. */
// Matched in group 3ai by the cut: with the address of gFrustum as one `la` (unsplit
// addresses) the rest of group 2o's C was the original's (19 aligned with split addresses).
// With the file's split addresses, gFrustum through its small alias (frustum.h) is that la.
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

            FrustumSetup((Frustum *)&gFrustumSmall, c->m_mesh->m_04, c->m_width * c->m_height,
                         run->m_10->m_4EC[s], run->m_10->m_4FC[s], run->m_10->m_50C[s],
                         run->m_10->m_51C[s], run->m_10->m_530, (int)c->m_rows, c->m_width,
                         c->m_height);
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

/* Three words between CModuleMenu's data and this file's colours (0x800C5E0C): a
 * word the old chunk_28 reads, the skid marks and the race module (gRace, mr3.h),
 * which most of the game reads. This file's: its first data, before the colours. */
int D_800C5E0C_def __asm__("D_800C5E0C") = 0;
int gSkidMarks_def __asm__("gSkidMarks") = 0;
int gRace_def __asm__("gRace") = 0;

/* The old chunk_28's head: from func_8004970C to func_80049AE8, the file's static
 * initializer. Its data follows the three words above (0x800C5E18-0x800C5F28: the
 * colours, then CModuleMr3's vtable). */

// A 0x74-byte object, built and torn down in pairs
struct Snd28 {
    u8 m_00[0x74];
};

// The game object
// The game's vtable: the entry at 0xD0
struct VtG28 {
    u8 m_00[0xD0];
    short m_D0;
    short m_D2;
    void (*m_D4)(void *o);
};
// The tables freed with the game (at its 0xC70)
struct Tabs28 {
    u8 m_00[0x28];
    void *m_28;
    void *m_2C;
    void *m_30;
    u8 m_34[0x10];
    int m_44;
    u8 m_48[0xC];
    int m_54;
    u8 m_58[8];
    int m_60;
};
struct Game28 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[0x4C];
    VtG28 *m_68;
    u8 m_6C[4];
    int m_70;
    int m_74;
    int m_78;
    int m_7C;
    int m_80;
    u8 m_84[0x18];
    u8 m_9C[0x274];
    void *m_310[2];
    u8 m_318[0x60];
    void *m_378;
    u8 m_37C[0xC0];
    void *m_43C[2];
    void *m_444[3];
    u8 m_450[0x820];
    Tabs28 *m_C70;
};

// A save: its settings, a 0x20-byte block and a 0x14-byte block
struct Blk28 {
    s8 m_00;
    s8 m_01;
    u8 m_02[2];
    int m[9];
};
struct Blk28b {
    int m[5];
};

extern int D_800CB1BC; // how many times each was constructed
extern int D_800CAFAC;
extern int D_800CAFA8;
extern int gReplayPathPlayed;
extern int D_800CAFB8; // two Snd28: declared small, so its address is an la
extern int D_800CB02C; // the second
extern int gReplayPathRecorded;
extern char *D_800C9E94; // names, by number
extern int D_800C5E2C;
extern int D_800C5E2C_w[] asm("D_800C5E2C"); // the same word, read the other way
// The same word again under a second name: not one of the chunk's small globals, so maspsx
// reads it with lui/lw, as func_80049B9C does
extern int D_800C5E2C_far;
SECOND_NAME("D_800C5E2C_far", "D_800C5E2C");
extern char D_800C5E3C[];
extern char D_800D4798;
extern int gCobjetAnims_28 asm("gCobjetAnims");
extern int D_800CB2C0; // small
extern int D_800C4938;
extern int gModels_28 asm("gModels");
extern int D_800CBE90;
extern int D_800CBE94;
extern int gGameMode;  // the mode (8 a championship)
extern int gGameSeats; // a Blk28, declared small
extern int D_800D5F70; // a Blk28b, declared small
// The race's settings (func_8004AFBC)
struct Tab28 {
    u8 m_00[0x18];
    int m_18;
    int m_1C, m_20, m_24; // the settings for the modes 3, 2 and 1
    int m_28[4][2];       // by player: two values
};
extern Tab28 gGameSettings;
extern int gGameSettingsSmall __asm__("gGameSettings"); // declared small: its address one la
extern int D_800D48B0[];
extern int D_800D48B0_la __asm__("D_800D48B0"); // declared small: its address one la
extern "C" {}
// A screen's layout (60 bytes, chunk_29's Sc29)
// The memory display's owner
// The display's vtable: the entry at 0x60
extern "C" {}

// The four values of a screen, then a sound set from them

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
int VSync(int mode);
void CModuleKeepDetach_28(Game28 *g) asm("CModuleKeepDetach");
void func_80050CA4(void *p);
int func_8004AFBC(void);
void HudFeedDelete(void *p, int f);
void ReplayPathInit(void *p);
void ReplayPathDelete(void *p, int f);
void func_8008A06C(Snd28 *s);
void func_8008A0C0(Snd28 *s, int f);
void func_8004970C(Game28 *g);
void func_800497AC(Game28 *g);
void func_800544A0(Game28 *g);
void ReplayPathFree(void *p);
void CModuleKeepStop_28(Game28 *g) asm("CModuleKeepStop");
void CModuleKeepDestroy_28(Game28 *g) asm("CModuleKeepDestroy");
void func_800498E4(Game28 *g);
void func_800499B8(Game28 *g);
char *func_800499DC(int i);
void func_80049A24(void);
void func_80049AE8(void);
char *func_80049B9C(int i, int x, int f);
}

void func_8004970C(Game28 *g) {
    int i;

    DisplaySetVSyncHook(DisplayTableGetDisplay(&gDisplayTable, g->m_18), 0, 0);
    VSync(0);
    RumbleStop((Rumble *)g->m_9C);
    VSync(0);
    for (i = 1; i >= 0; i--) {
        if (g->m_310[i]) {
            HudFeedDelete(g->m_310[i], 3);
            g->m_310[i] = 0;
        }
    }
    CModuleKeepDetach_28(g);
}

/* The game ended: its race and sounds released, its tables freed, the
 * virtual function at 0xD0, then the globals it had saved put back. */
void func_800497AC(Game28 *g) {
    func_800544A0(g);
    FrustumFree((Frustum *)&gFrustumSmall);
    ReplayPathFree(&gReplayPathPlayed);
    ReplayPathFree(&gReplayPathRecorded);
    if (g->m_C70->m_30) {
        delete[] (u8 *)g->m_C70->m_30;
        g->m_C70->m_30 = 0;
    }
    if (g->m_C70->m_2C) {
        delete[] (u8 *)g->m_C70->m_2C;
        g->m_C70->m_2C = 0;
    }
    if (g->m_C70->m_28) {
        delete[] (u8 *)g->m_C70->m_28;
        g->m_C70->m_28 = 0;
    }
    g->m_68->m_D4((u8 *)g + g->m_68->m_D0);
    CModuleKeepStop_28(g);
    gCobjetAnims_28 = g->m_70;
    D_800C4938 = g->m_74;
    gModels_28 = g->m_78;
    D_800CBE90 = g->m_7C;
    D_800CBE94 = g->m_80;
}

void func_800498E4(Game28 *g) {
    int i;

    for (i = 1; i >= 0; i--) {
        if (g->m_43C[i]) {
            operator delete(g->m_43C[i]);
            g->m_43C[i] = 0;
        }
    }
    for (i = 2; i >= 0; i--) {
        if (g->m_444[i]) {
            operator delete(g->m_444[i]);
            g->m_444[i] = 0;
        }
    }
    gCobjetAnims_28 = g->m_70;
    D_800C4938 = g->m_74;
    gModels_28 = g->m_78;
    D_800CBE90 = g->m_7C;
    D_800CBE94 = g->m_80;
    CModuleKeepDestroy_28(g);
}

void func_800499B8(Game28 *g) {
    func_80050CA4(g->m_378);
}

char *func_800499DC(int i) {
    sprintf(&D_800D4798, D_800C5E3C, *(char **)((u8 *)&D_800C9E94 + (i << 2)), D_800C5E2C);
    return &D_800D4798;
}

/* The static objects destroyed, the last time. */
void func_80049A24(void) {
    if (--D_800CAFA8 == 0) {
        Snd28 *b = (Snd28 *)&D_800CAFB8;

        if (b) {
            Snd28 *p = (Snd28 *)&gReplayPathRecorded;

            while (p != b) {
                p--;
                func_8008A0C0(p, 2);
            }
        }
    }
    if (--D_800CAFAC == 0) {
        ReplayPathDelete(&gReplayPathRecorded, 2);
    }
    if (--D_800CB1BC == 0) {
        ReplayPathDelete(&gReplayPathPlayed, 2);
    }
}

/* The static objects constructed, the first time. */
void func_80049AE8(void) {
    if (++D_800CB1BC == 1) {
        ReplayPathInit(&gReplayPathPlayed);
    }
    if (++D_800CAFAC == 1) {
        ReplayPathInit(&gReplayPathRecorded);
    }
    if (++D_800CAFA8 == 1) {
        Snd28 *p = (Snd28 *)&D_800CAFB8;
        int i;

        for (i = 1; i != -1; i--) {
            func_8008A06C(p);
            p++;
        }
    }
}

/* The file's .data (0x800C5E18), all named (this chunk's strings are in
 * .rodata: no -fwritable-strings): a header's colours, the start of the file,
 * a word and the pointer to it read with $gp, the module's name and its
 * level's file, CModuleMr3's vtable (its entries chunk_28's to chunk_38's;
 * GCC wrote it here, before the rest of the file's data), the scene's
 * files, the class table's names, the screens' layouts and two strings. */
static int sColours[4] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int D_800C5E28 = 0;
int *D_800C5E2C_def __asm__("D_800C5E2C") = &D_800C5E28;
char D_800C5E30[] = "CModuleMr3";
char D_800C5E3C[] = "Data\\Final\\%s%s.Vrm";
extern "C" {
void Vt28Mr3Delete() __asm__("_._10CModuleMr3");
void Mr3Start(), func_8005215C(), func_800549EC();
void func_8003FF44(), func_8003FF3C(), func_8003FF34(), func_8003FF2C(), func_8003FF24();
void func_8003FF1C(), func_8003FF14(), func_800547F4(), func_8003FF04(), func_8003FEFC();
void Vt28SetActive() __asm__("SetActive__7CModulei");
void Vt28SetVisible() __asm__("SetVisible__7CModulei");
void func_8003FE78(), Mr3SetupRace();
VtEntry gCModuleMr3Vtable_def[27] __asm__("_vt.10CModuleMr3") = {
    VT_NONE,
    VT_FUNC(Vt28Mr3Delete),
    VT_FUNC(Mr3Setup),
    VT_FUNC(Mr3Start),
    VT_FUNC(func_8005215C),
    VT_FUNC(func_800549EC),
    VT_FUNC(func_800497AC),
    VT_FUNC(func_800498E4),
    VT_FUNC(func_8003FF44),
    VT_FUNC(func_8003FF3C),
    VT_FUNC(func_8003FF34),
    VT_FUNC(func_8003FF2C),
    VT_FUNC(func_8003FF24),
    VT_FUNC(func_8003FF1C),
    VT_FUNC(func_8003FF14),
    VT_FUNC(func_800547F4),
    VT_FUNC(func_8003FF04),
    VT_FUNC(func_8003FEFC),
    VT_FUNC(CModuleMr3DisplayOn),
    VT_FUNC(CModuleMr3DisplayOff),
    VT_FUNC(CModuleMr3Attach),
    VT_FUNC(func_8004970C),
    VT_FUNC(Vt28SetActive),
    VT_FUNC(Vt28SetVisible),
    VT_FUNC(func_8003FE78),
    VT_FUNC(Mr3SetupRace),
    VT_FUNC(func_800499B8),
};
}

/* The .sbss of CModuleMr3's file (0x800CAE90-0x800CB1C0; docs/data_map.md,
 * ".bss"), after func_80049AE8, the file's static initializer: the two replay
 * paths (0x118 bytes each) and the pair of 0x74-byte objects, with their users
 * counts (D_800CB1BC the played path's, D_800CAFAC the recorded one's,
 * D_800CAFA8 the pair's), under names of their own so the order is theirs.
 * Other chunks read words inside them by names of their own (second names).
 * D_800CAFB0 and D_800CB1B8 are words nothing reads. */
extern "C" {
char gReplayPathPlayed_def[0x118] asm("gReplayPathPlayed");
int D_800CAFA8_def asm("D_800CAFA8");
int D_800CAFAC_def asm("D_800CAFAC");
int D_800CAFB0_def[2] asm("D_800CAFB0");
Snd28 D_800CAFB8_def[2] asm("D_800CAFB8");
char gReplayPathRecorded_def[0x118] asm("gReplayPathRecorded");
int D_800CB1B8_def asm("D_800CB1B8");
int D_800CB1BC_def asm("D_800CB1BC");
}
__asm__(".globl D_800CAF80, D_800CB014, D_800CB02C, D_800CB088, D_800CB190, D_800CB194");
SECOND_NAME("D_800CAF80", "gReplayPathPlayed + 0xF0");
SECOND_NAME("D_800CB014", "D_800CAFB8 + 0x5C");
SECOND_NAME("D_800CB02C", "D_800CAFB8 + 0x74");
SECOND_NAME("D_800CB088", "D_800CAFB8 + 0xD0");
SECOND_NAME("D_800CB190", "gReplayPathRecorded + 0xF0");
SECOND_NAME("D_800CB194", "gReplayPathRecorded + 0xF4");
