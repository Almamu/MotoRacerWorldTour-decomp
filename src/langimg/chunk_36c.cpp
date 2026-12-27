#include "common.h"
#include "match.h"
#include "langimg/vecmath.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/seq.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/racepanel.h"
#include "langimg/font.h"
#include "langimg/screen.h"
#include "langimg/gamestate.h"

/* chunk_36 from func_80059ECC on, with GCSE again (GCC 2.91.66, -G8, split addresses;
 * docs/matching/issue-37-langimg-chunk36.md): func_8005A148 matches only with it. */

extern "C" {
// A GCC 2 vtable entry
struct VtEntry36 {
    short m_delta;
    short m_index;
    void *m_func;
};
struct Vec36 {
    int x, y, z;
};
struct Pose36 {
    u8 m_00[4];
    short m_04;
    u8 m_06[4];
    short m_0A;
    u8 m_0C[4];
    short m_10;
    u8 m_12[2];
    Vec36 m_14; // the translation
};
struct Body36 {
    u8 m_00[0x34];
    Pose36 *m_34;
};
// A section of the track (race.h's TrackSection)
struct Sec36 {
    short m_00;
    s8 m_02; // -1: the end of the track
    u8 m_03;
    u32 m_04; // bit 1: counted
    int m_08; // how many points
    u8 m_0C[0x44];
    struct Sec36 *m_50; // the next section
};
// An entry of the run's list at 0x1E3C (12 bytes)
struct Ent36 {
    int m_00;
    int m_04;
    short m_08;
};
struct List36 {
    int m_00;
    Ent36 m_04[5];
    Ent36 m_40;
};
// An entry of D_800C9EE0's table (20 bytes)
struct Rec36 {
    u8 m_00[8];
    int m_08;
    u8 m_0C[8];
};
struct Step36 {
    int m_00;
    int m_04;
};
// A slot of the race's (0x4C bytes), an object with a vtable at 0xC
struct Slot36 {
    u8 m_00[4];
    int m_04;
    u8 m_08[4];
    VtEntry36 *m_0C;
    int m_10;
    int m_14;
    u8 m_18[0x20];
    int m_38;
    int m_3C;
    u8 m_40[8];
    int m_48;
};

extern int D_800C8A70[];
extern void *gHud;
extern int D_800D5F6C;
extern Rec36 *D_800C9EE0;
extern int D_800C8A74[]; // not small: its address split, as the original loads it
void *func_80070D98(void *l, int i);
void func_80070D54(void *a, Vec36 *out);
int func_80063A5C(Body36 *b);
extern int gGameMode;
extern int D_800D5FC0;
extern int D_800D5FC4;
extern char D_800C690C[];
extern char D_800C691C[];
extern char D_800C6920[];
extern char D_800C692C[];
extern char D_800C6938[];
extern char D_800C6948[];
extern char D_800C695C[];
extern char D_800C696C[];
extern char D_800C6980[];
extern char D_800C6988[];
extern char D_800C6990[];
extern char D_800C6998[];
extern int D_800D5FC8;
extern int gGameFlagIndex;
extern int D_800D5F2C;
extern int *D_800C9EEC;
int func_8005102C(Race *r, int a);
int ChampionshipCurrent_36(void) asm("ChampionshipCurrent");
int ChampProgressCurrent_36(void) asm("ChampProgressCurrent");
int ChampAtLastRace_36(int a, int b) asm("ChampAtLastRace");
int ChampAtLastStage_36(int a) asm("ChampAtLastStage");
int func_8005A148(CModuleMr3 *o);

int sprintf(char *buf, const char *fmt, ...);
int HudListAdd(void *c, int a, Slot36 *s, short b);
void func_800557C4(CModuleMr3 *o);
void *SceneFindPage(void *s, const char *name);
void *func_80040178(CModuleGameMenu *o, void *h, const char *name, ...);
void func_80048CFC(CModuleMr3 *o);
void GameMenuOpenMenu(CModuleGameMenu *o, const char *name, int idx, int x);
void func_8004FFE4(Race *r, int a);
void GameMenuFillScore(CModuleGameMenu *o, Race *r);
Step36 *func_80052120(void *s);
int func_80051EA4(void *s, CModuleMr3 *o);
void HudListRemoveId(void *c, int id);

Sec36 *func_8007142C(void *track, int i);
int func_80071994(void *track, int deep, Sec36 **pe, int *pi, Vec36 *x, int *pr, int *pflag);
int func_80070E20(Sec36 *a, Sec36 *b);
int func_800593CC(CModuleMr3 *o, int x, RaceEntry *b);
void func_80059960(CModuleMr3 *o, int x, RaceEntry *b, void *l);
void func_80059B54(CModuleMr3 *o, int i, int s, int a);
int func_80059BE8(CModuleMr3 *o);
int func_80059CD4(CModuleMr3 *o);
int func_80059ECC(CModuleMr3 *o);
int func_80059FAC(CModuleMr3 *o);
int func_8005A594(void);
}

int func_80059ECC(CModuleMr3 *o) {
    int i;
    RaceEntry *b = o->m_race->m_entries;

    for (i = 0; i < 5; b++, i++) {
        if ((((u32)b->m_flags >> 6) & 1) && b->m_flagBytes[1] == 1 &&
            (int)(b->m_flags << 26) >> 27 == 1 && gRace->m_race->m_10->m_state != 6 &&
            gRace->m_race->m_10->m_state != 5 && o->m_race->m_1DF4 < -4000 && !b->m_player.m_on) {
            b->m_327 = 25;
        }
    }
    return 1;
}

int func_80059FAC(CModuleMr3 *o) {
    int r = 0;

    if (!func_80059CD4(o)) {
        if (!D_800D5F6C) {
            VtEntry36 *v;

            if (o->m_race->m_00 & 0xA8) {
                char buf[32];
                void *h = SceneFindPage(o->m_B8->m_A0, D_800C690C);

                sprintf(buf, D_800C691C, D_800D5FC0);
                func_80040178(o->m_B8, h, D_800C6920, buf);
                sprintf(buf, D_800C691C, D_800D5FC4);
                func_80040178(o->m_B8, h, D_800C692C, buf);
                GameMenuOpenMenu(o->m_B8, D_800C690C, 6, 0);
            } else if (gGameMode != 2) {
                if (gGameMode == 4) {
                    GameMenuOpenMenu(o->m_B8, D_800C6938, 0, 0);
                }
            } else {
                GameMenuOpenMenu(o->m_B8, D_800C6948, 6, 0);
            }
            v = (VtEntry36 *)&o->m_vtable[22];
            ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
            r = 1;
            o->m_380 = 0;
            v = (VtEntry36 *)&o->m_vtable[24];
            ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
        } else {
            func_80048CFC(o);
        }
    }
    return r;
}

// The run's bike k, or 0
static inline RaceEntry *Bike36At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

int func_8005A148(CModuleMr3 *o) {
    int r = 0;
    RaceEntry *b = Bike36At(o->m_race, o->m_race->m_1E24[0]);

    if (!func_80059CD4(o)) {
        if (!D_800D5F6C) {
            VtEntry36 *v;
            int place = func_8005102C(o->m_race, 0);

            switch (gGameMode) {
            case 8: {
                int a = ChampionshipCurrent_36();
                int c = ChampProgressCurrent_36();
                int k = D_800D5FC8;
                int m = gGameFlagIndex;

                if (k != -1) {
                    GameMenuOpenMenu(o->m_B8, D_800C695C, 1, 0);
                } else if (ChampAtLastRace_36(a, c)) {
                    if (place < 3) {
                        if (m != k) {
                            GameMenuOpenMenu(o->m_B8, D_800C695C, 1, 0);
                        } else if (ChampAtLastStage_36(c)) {
                            GameMenuOpenMenu(o->m_B8, D_800C695C, 1, 0);
                        } else {
                            GameMenuOpenMenu(o->m_B8, D_800C696C, 1, 0);
                        }
                    } else {
                        GameMenuOpenMenu(o->m_B8, D_800C695C, 1, 0);
                    }
                } else {
                    GameMenuOpenMenu(o->m_B8, D_800C696C, 1, 0);
                }
                break;
            }
            case 4:
                if (!b->m_41) {
                    if (D_800D5F2C >= *D_800C9EEC - 1) {
                        GameMenuOpenMenu(o->m_B8, D_800C6980, 0, 0);
                    } else {
                        GameMenuOpenMenu(o->m_B8, D_800C696C, 0, 0);
                    }
                } else {
                    GameMenuOpenMenu(o->m_B8, D_800C6938, 0, 0);
                }
                break;
            default:
                if (o->m_race->m_00 & 0xA8) {
                    char buf[32];
                    void *h = SceneFindPage(o->m_B8->m_A0, D_800C690C);
                    Race *run;
                    RaceEntry *p, *q;

                    sprintf(buf, D_800C691C, D_800D5FC0);
                    func_80040178(o->m_B8, h, D_800C6920, buf);
                    sprintf(buf, D_800C691C, D_800D5FC4);
                    func_80040178(o->m_B8, h, D_800C692C, buf);
                    run = o->m_race;
                    p = Bike36At(run, run->m_1E24[0]);
                    q = Bike36At(run, run->m_1E24[1]);
                    if (run->m_00 == 0x20) {
                        IntToStr(buf, p->m_0C);
                        func_80040178(o->m_B8, h, D_800C6988, buf);
                        IntToStr(buf, q->m_0C);
                        func_80040178(o->m_B8, h, D_800C6990, buf);
                    } else {
                        TimeToStr(buf, p->m_04, 0);
                        func_80040178(o->m_B8, h, D_800C6988, buf);
                        TimeToStr(buf, q->m_04, 0);
                        func_80040178(o->m_B8, h, D_800C6990, buf);
                    }
                    GameMenuOpenMenu(o->m_B8, D_800C690C, 2, 0);
                } else if (o->m_race->m_00 & 0x54) {
                    GameMenuOpenMenu(o->m_B8, D_800C6948, 2, 0);
                } else {
                    GameMenuOpenMenu(o->m_B8, D_800C6998, 2, 0);
                }
                break;
            }
            v = (VtEntry36 *)&o->m_vtable[22];
            ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
            r = 1;
            v = (VtEntry36 *)&o->m_vtable[24];
            o->m_380 = 0;
            ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
        } else {
            func_80048CFC(o);
        }
    }
    return r;
}

int func_8005A594(void) {
    return 1;
}

extern "C" {
struct Marks36 {
    u8 m_00[4];
    u8 (*m_04)[8];
};
struct Ctl36 {
    u8 m_00[0x330];
};
struct Pl36 {
    u8 m_00[0xF0];
    int m_F0;
    int m_F4;
};
// A track's entry (0x1C bytes)
struct Trk36 {
    u8 m_00[0x18];
    int m_18; // its kind
};
struct Lvl36 {
    u8 m_00[4];
    Trk36 *m_04;
};
struct Tab36_3 {
    int m_00[3];
};
struct Tab36_5 {
    int m_00[5];
};
struct Txt36 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x34];
    int m_3C;
    u8 m_40[4];
    int m_44;
    u8 m_48[2];
    short m_4A;
};
struct Mark36 {
    u8 m_00[2];
    s8 m_02;
    u8 m_03[5];
};

extern int D_800C8DBC;
extern int D_800CB3BC;
extern int D_800CB3C4;
extern int D_800CB410;
extern int gReplayPathPlayed;
extern char D_800C69A4[];
extern char D_800C69B0[];
extern char D_800C69C0[];
extern char D_800C6828[];
extern char D_800C6848[];
extern char D_800C69CC[];
extern char D_800C69D8[];
extern char D_800C69E8[];
extern char D_800C69F8[];
extern char D_800C6A0C[];
extern char D_800C6818[];
extern char D_800C6A18[];
extern char D_800C6A28[];
extern char D_800C6A34[];
extern char D_800C6A44[];
extern char D_800C6A50[];
extern char D_800C6AA8[];
extern int D_800D5F00;
extern int D_800D5F14;
extern int D_800D5F28;
extern int D_800D5F08;
extern int D_800D5F0C;
extern int D_800D5F18;
extern int D_800D5F1C;
extern int D_800D5F20;
extern int D_800D5F24;
extern int D_800D5EFC;
extern int D_800D5F04;
extern int D_800D5F30;
extern int gGameTrack;
extern int D_800CB3A0;
extern Lvl36 *D_800C6710;
extern Tab36_3 D_800C6A5C;
extern Tab36_3 D_800C6A68;
extern Tab36_3 D_800C6A74;
extern Tab36_5 D_800C6A80;
extern Tab36_5 D_800C6A94;
extern int D_800D5F70[];
extern Mark36 D_800D5E68[];
extern int D_800CA940;
extern int D_800CA94C;
extern void *D_800C89FC;
extern void *D_800C8A00;
extern int D_800C6770[2];
extern int D_800C679C;
extern int D_800C67A0;
extern int D_800C67A4;
extern int D_800C67A8;
extern short D_800CBD48[4];
extern int D_800D5EC4;
extern int gParticles[];
extern void *gSkidMarks;

void func_8006FE5C(int *a);
void func_8004FE88(Race *r);
void func_800A0248_36(List36 *l) asm("func_800A0248");
void func_80048CF4(CModuleMr3 *o, char *name, int *v, int a);
int func_800B6318(void);
void func_800A6788(int a, int b);
void HudFeedClear(void *a);
void HudListUpdate(void *a, int b);
Txt36 *HudListAddText(void *c, int a, char *s, int d, int e, int f, int g);
void ReplayInputRewind(void *a);
void ReplayInputClear(void *a);
void func_8005F380(Ctl36 *c);
void func_8004C1BC(CModuleMr3 *o, int a, int b);
void func_8004C38C(CModuleMr3 *o);
void func_8005148C(RaceEntry *b, void *e);
void func_8008386C(void *t, int i);
void func_80083A44(void *t, int i);
void *memset(void *d, int c, unsigned n);
void func_80085258(CModuleMr3 *o);
void func_80050850(Race *r, int a);
void func_800507B0(Race *r);
void ParticlesReset(int *a);
void SkidMarksReset(void *a);
void func_80072DA0(void *a, Race *r);
void func_80057CF4(CModuleMr3 *o);
void func_8005A59C(CModuleMr3 *o);
}

// How many bikes are in the race
static inline int InRace36(Race *r) {
    int n = 0;
    RaceEntry *b;

    // The first bike first: the original sets the end pointer before the walk's
    RaceEntry *e = r->m_entries;

    b = &r->m_entries[4];
    do {
        if (((u32)b->m_flags >> 6) & 1) {
            n++;
        }
    } while (b-- != e);
    return n;
}
// How many bikes of a kind are in the race, the end pointer set before the walk's start as the
// original's
static inline int OfKind36e(Race *r, int kind) {
    int n = 0;
    RaceEntry *b;
    RaceEntry *e = r->m_entries;

    b = &r->m_entries[4];
    do {
        if ((((u32)b->m_flags >> 6) & 1) && (int)(b->m_flags << 26) >> 27 == kind) {
            n++;
        }
    } while (b-- != e);
    return n;
}

// The kinds of tracks with the second set of tunes
#define KIND36(k) ((k) == 1 || (k) == 2 || (k) == 4 || (k) == 5 || (k) == 6)

// Group D46 matched it: the race read as o->m_race everywhere from the 1E08 test on (no r), so
// GCSE's PRE register for it covers the 1E08 test, the 1DF4 store, the counts (whose copy of it
// then survives) and the placement loop (the load after Mr3ResetEntry is PRE's), and it takes the
// original's $a3; and the tune's x pinned to $v0.
/* The race (re)started: its settings registered on the first start, the HUD's messages set up,
 * the tune chosen, the bikes, cameras and racers reset; or, when the replay can't start, the
 * race's two handlers called instead. */
extern Mark36 D_800D5E68_s[1] asm("D_800D5E68");
extern int D_800D5F70_s asm("D_800D5F70");
// Group X2: the entries' clearing loop stepping a pointer, D_800D5E68 and D_800D5F70 through small
// aliases (71 -> 55 aligned).
void func_8005A59C(CModuleMr3 *o) {
    int ok = 1;
    int i;

    o->m_358 = 1;
    if (!o->m_304) {
        D_800C8DBC = RandTimeSeed();
    }
    RandSeed(1, D_800C8DBC);
    if (!o->m_B8) {
        // A workaround: the kind set first, pinned to $a1 behind OPAQUE (GCC loads constant
        // arguments in order, the runner's address first; the original sets $a1 first).
        register int kind asm("$5") = 0x12;

        OPAQUE(kind);
        o->m_B8 = (CModuleGameMenu *)ModuleRunnerFind(&gModuleRunner, kind, 5);
        o->m_B8->m_138 = o;
    }
    if (D_800D5F6C) {
        ok = ((Pl36 *)o->m_2FC)->m_F4 && ((Pl36 *)o->m_2FC)->m_F0 > 0;
    }
    if (ok) {
        GameMenuKeys *l;
        int music;

        D_800CB3BC = 0;
        D_800CB3C4 = -1;
        D_800CB410 = 0;
        if (o->m_race->m_00 == 2) {
            func_8006FE5C(&gReplayPathPlayed);
        }
        Mr3KeepGhost(o);
        func_8004FE88(o->m_race);
        o->m_382 = 1;
        if (o->m_race->m_1E3C) {
            func_800A0248_36((List36 *)o->m_race->m_1E3C);
        }
        if (!o->m_2F8) {
            func_80048CF4(o, D_800C69A4, &D_800D5F00, gGameMode);
            func_80048CF4(o, D_800C69B0, &D_800D5F14, D_800D5FC8);
            func_80048CF4(o, D_800C69C0, &D_800D5F28, (o->m_race->m_00 & 0xA8) ? 2 : 1);
            func_80048CF4(o, D_800C6828, &D_800D5F08, -1);
            func_80048CF4(o, D_800C6848, &D_800D5F0C, -1);
            gGameFlagIndex = -1;
            func_80048CF4(o, D_800C69CC, &D_800D5F18, -1);
            func_80048CF4(o, D_800C69D8, &D_800D5F1C, 0);
            func_80048CF4(o, D_800C69E8, &D_800D5F20, 0);
            if (gGameMode == 8) {
                int *p = (int *)ChampProgressCurrent_36();
                int q = ChampionshipCurrent_36();

                func_80048CF4(o, D_800C69CC, &D_800D5F18, *p);
                func_80048CF4(o, D_800C69D8, &D_800D5F1C, ChampAtLastRace_36(q, (int)p));
                func_80048CF4(o, D_800C69E8, &D_800D5F20, ChampAtLastStage_36((int)p));
            }
            func_80048CF4(o, D_800C69F8, &D_800D5F24, 0);
            if (gGameMode == 4 && D_800D5F2C >= *D_800C9EEC - 1) {
                func_80048CF4(o, D_800C69F8, &D_800D5F24, 1);
            }
        }
        func_80048CF4(o, D_800C6A0C, &D_800D5EFC, o->m_304);
        if (!o->m_304) {
            func_80048CF4(o, D_800C6818, &D_800D5F04, -1);
        }
        l = &o->m_B8->m_keys;
        GameMenuKeysInit(l);
        if (!(o->m_race->m_00 & 0xA8) && !o->m_304) {
            GameMenuKeysAdd(l, 2, SceneFindPage(o->m_B8->m_A0, D_800C6A18), 0, 20000, 14, 0, 1, 1);
            GameMenuKeysAdd(l, 1, SceneFindPage(o->m_B8->m_A0, D_800C6A28), 0, 5000, -1, 1, 0, 1);
            if (InRace36(o->m_race) >= 2 || (o->m_race->m_00 & 0x102)) {
                GameMenuKeysAdd(l, 3, SceneFindPage(o->m_B8->m_A0, D_800C6A34), 0, 20000, 15, 0, 1,
                                1);
            }
            GameMenuKeysAdd(l, 5, SceneFindPage(o->m_B8->m_A0, D_800C6A44), 0, -1, -1, 0, 0, 1);
            if (gGameMode == 8) {
                GameMenuKeysAdd(l, 4, SceneFindPage(o->m_B8->m_A0, D_800C6A50), 0, 20000, -1, 0, 0,
                                1);
            }
        }
        if (o->m_304) {
            int t = (gTimerNowWord << 2) >> 11;
            int k3 = t % 3;
            int k1 = t & 1;

            if (!D_800D5F04) {
                Tab36_3 a = D_800C6A5C;

                D_800CB3A0 = a.m_00[k3];
            } else {
                int a[2];
                int k = o->m_race->m_10->m_state;
                // A workaround: x pinned to $v0. Set first in both arms (the original takes them
                // into the branches' delay slots) it lives one insn longer than y, and y takes $v0
                // (2 aligned; set second in the else arm, the arm's constants swap).
                register int x asm("$2");
                int y;

                // The pair stored at the join, as the original interleaves the stores with the
                // index's sll and the address (group D37).
                if (KIND36(k)) {
                    x = 2;
                    y = 5;
                } else {
                    x = 8;
                    y = 9;
                }
                // Pinned: $a0 has many sets, so sched1 doesn't raise the sll as a birth and it
                // stays above the stores (plain, or a[k1]: 23 aligned)
                register int off asm("$4") = k1 << 2;
                a[0] = x;
                a[1] = y;

                D_800CB3A0 = *(int *)((char *)a + off);
            }
            music = D_800CB3A0;
        } else {
            int kind = D_800C6710->m_04[gGameTrack].m_18;
            Tab36_3 a = D_800C6A68;
            Tab36_3 b = D_800C6A74;
            Tab36_5 c = D_800C6A80;
            Tab36_5 d = D_800C6A94;
            Tab36_3 e = D_800C6A5C;

            if (D_800D5F6C) {
                if (func_800B6318() * 2 / 32767 == 1) {
                    music = e.m_00[func_800B6318() * 2 / 32767];
                } else {
                    int k = func_800B6318() * 4 / 32767;

                    if (KIND36(kind)) {
                        music = d.m_00[k];
                    } else {
                        music = c.m_00[k];
                    }
                }
            } else {
                int k = func_800B6318() * 2 / 32767;

                if (KIND36(kind)) {
                    music = b.m_00[k];
                } else {
                    music = a.m_00[k];
                }
            }
        }
        func_800A6788(music, 1);
        {
            // A pin: the original loads m_498 into $a0 for the first bitfield clear (ours $a2)
            register Mr3Step *mb asm("$4") = o->m_498;

            mb->m_15 = 0;
        }
        o->m_498->m_19 = 0;
        // In a do (the sweep's; 91 to 86 aligned with the next one)
        do {
            o->m_498->m_17 = 0;
        } while (0);
        if (o->m_310[0]) {
            HudFeedClear(o->m_310[0]);
        }
        if (o->m_310[1]) {
            HudFeedClear(o->m_310[1]);
        }
        HudListUpdate(gHud, 1);
        if (D_800D5F6C) {
            Txt36 *t = HudListAddText(gHud, 0, D_800C6AA8, 0, 0, 0xFFFF, 0);

            if (t) {
                t->m_4A = 0x12;
                t->m_04 = 0;
                t->m_3C = 0;
                t->m_44 = 0x10;
            }
        }
        {
            Seq *s;

            // A pin: the argument in $a0 set before the loop's guard and again after the step, so
            // the guard's beqz takes it from before (the original's slot) and the loop's label is
            // at the call; with the plain copy in the body, the label sits on the copy and the beqz
            // takes the next block's lui (one insn more).
            register Seq *a asm("$4");

            s = o->m_6C->m_first;
            a = s;
            if (s) {
                do {
                    SeqResetLinks(a, -1);
                    s = s->m_next;
                    a = s;
                } while (s);
            }
        }
        o->m_B8->m_154 = -1;
        TimerReset(&gTimer);
        o->m_race->m_1DF0 = o->m_race->m_10->m_564[D_800D5F30] * 1000;
        if (o->m_race->m_00 & 0x54) {
            if (o->m_304) {
                ReplayInputRewind(o->m_308);
            } else {
                ReplayInputClear(o->m_308);
            }
        }
        for (i = 1; i >= 0; i--) {
            func_8005F380(&((Ctl36 *)o->m_2F0)[i]);
        }
        for (i = 1; i >= 0; i--) {
            VtEntry36 *v = &((Slot36 *)o->m_C74)[i].m_0C[5];

            ((void (*)(void *))v->m_func)((char *)&((Slot36 *)o->m_C74)[i] + v->m_delta);
        }
        switch (DisplayTableGetDisplay(&gDisplayTable, o->m_display)->m_screens.m_layout) {
        case -1:
        case 1:
            break;
        case 0:
            func_8004C1BC(o, 1, -1);
            func_8004C1BC(o, 0, 0);
            break;
        case 2:
        case 3:
            func_8004C1BC(o, 0, 0);
            func_8004C1BC(o, 1, 1);
            break;
        }
        if (o->m_304) {
            o->m_race->m_1E08 = 1;
            o->m_498->m_idx = 1;
        } else if (o->m_race->m_1E08 != 1) {
            o->m_race->m_1E08 = 1;
            if (!o->m_2F8) {
                o->m_498->m_idx = 0;
            } else {
                o->m_498->m_idx = 7;
            }
        }
        o->m_race->m_1DF4 = -6000;
        func_8004C38C(o);
        Mr3ShowGhost(o);
        TrackReset(o->m_3EC, o);
        {
            int n;
            int a[5];

            n = OfKind36e(o->m_race, 1) + OfKind36e(o->m_race, 2);
            for (i = 4; i != 0; i--) {
                a[i] = -1;
            }
            for (; i < n; i++) {
                int k = (&D_800D5F70_s)[i];
                RaceEntry *b = &o->m_race->m_entries[k];
                // a[i]'s address taken here, so &a's GCSE copy lives two insns in the loop and
                // loop.c hoists it (one insn: "not desirable"), and the address is a reduced giv
                // stepping $s2 as the original's (group D37). The store before the call goes in
                // its delay slot, as the original's; a[i] = i there was 31 aligned.
                int *pa = &a[i];

                if ((((u32)b->m_flags >> 6) & 1) &&
                    (u32)(((int)(b->m_flags << 26) >> 27) - 1) < 2) {
                    *pa = i;
                    Mr3ResetEntry(o, b, k, i);
                }
            }
            n = OfKind36e(o->m_race, 3);
            for (i = 0; i < n; i++) {
                int k = o->m_race->m_1E2B[i];

                Mr3ResetEntry(o, Bike36At(o->m_race, k), k, a[o->m_race->m_1E24[i]]);
            }
        }
        if (!o->m_304) {
            Race *r = o->m_race;
            Mark36 *mk;

            // D_800D5E68 is the last bike's mark (chunk_31 reads (&D_800D5E68)[i - 4] as well)
            for (i = 4, mk = D_800D5E68_s; i >= 0; i--, mk--) {
                mk->m_02 = ((u32)r->m_entries[i].m_flags >> 6) & 1;
            }
            if (!o->m_304) {
                for (i = 4; i >= 0; i--) {
                    o->m_race->m_194[i] = -1;
                }
            }
        }
        if (o->m_AC) {
            int n = 0;
            RaceEntry *b = o->m_race->m_entries;
            int j;

            for (j = 0; j < 5; j++, b++) {
                if ((b->m_flags & 0x7E) == 0x42) {
                    int m = n++;

                    func_8005148C(b, ((Marks36 *)o->m_AC)->m_04[m]);
                }
            }
        }
        FrustumSetView((Frustum *)&gFrustumSmall, D_800CA940, D_800CA94C, 0x800, 0);
        for (i = 1; i >= 0; i--) {
            FrustumSetView(&o->m_49C[i], o->m_49C[i].m_farMax, o->m_49C[i].m_baseHalfFov, 0x800, 0);
        }
        RacePanelSetup(gRacePanel, o);
        for (i = 1; i >= 0; i--) {
            D_800C6770[i] = -1;
            if (D_800C89FC) {
                func_8008386C(D_800C89FC, i);
            }
            if (D_800C8A00) {
                func_80083A44(D_800C8A00, i);
            }
        }
        D_800C67A8 = 0;
        D_800C67A4 = 0;
        D_800C67A0 = 0;
        D_800C679C = 0;
        memset(D_800CBD48, 0, 8);
        {
            // A pin, as the SeqResetLinks loop's: the argument set before the loop and again after
            // each call, so the bgez's slot takes the copy and the call after the loop finds o
            // already in $a0 (its slot a nop, as the original's; with o passed, ours copies it
            // there again). m_498's pointer then pinned to $a0 too, or the scheduler hoists the
            // copy above the store and m_498 takes $a1.
            register CModuleMr3 *a asm("$4");

            {
                register Mr3Step *mb asm("$4") = o->m_498;

                mb->m_lo = 0x1FFFFF;
            }
            a = o;
            for (i = 2; i >= 0; i--) {
                Mr3ClearPlace(a, i);
                a = o;
            }
            func_80085258(a);
        }
        if (!o->m_304) {
            func_80050850(o->m_race, 1);
        }
        func_800507B0(o->m_race);
        if (!o->m_304) {
            D_800D5EC4 = 0;
        } else if (D_800D5F6C) {
            D_800D5EC4 = 1;
        }
        ParticlesReset(gParticles);
        SkidMarksReset(gSkidMarks);
        o->m_2F8++;
        if (Bike36At(o->m_race, o->m_race->m_1E24[0])) {
            func_80072DA0((void *)o->m_3F4, o->m_race);
        }
        func_80057CF4(o);
        if (o->m_race->m_00 & 0x30) {
            Race *r = o->m_race;
            // The first entry set in the loop's init: at its declaration, its add comes before
            // the counter's clear
            RaceEntry *e;
            int j;

            for (j = 0, e = r->m_entries; j < 5; e++, j++) {
                if (((u32)e->m_flags >> 6) & 1) {
                    e->m_0C = 0;
                    e->m_0E = 0;
                }
            }
        }
    } else {
        VtEntry36 *v;

        v = (VtEntry36 *)&o->m_vtable[24];
        ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
        v = (VtEntry36 *)&o->m_vtable[23];
        ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
        func_80048CFC(o);
    }
}

// The word after its jump table, the end of this file's .rodata
extern "C" const int D_800B76FC __attribute__((section(".rodata"))) = 0;

/* The file's .data (0x800C690C): its strings, several read more than once
 * (chunk_36 and chunk_36b declare the first twelve too), the tracks' tables
 * and chunk_37's bike name: all named, declared above, so not small data. */
char D_800C690C[] = "EndTwoPlayers";
char D_800C691C[] = "%d";
char D_800C6920[] = "f_score1";
char D_800C692C[] = "f_score2";
char D_800C6938[] = "QA_Eliminated";
char D_800C6948[] = "EndRestartReplay";
char D_800C695C[] = "EndReplayExit";
char D_800C696C[] = "EndNextReplayRetire";
char D_800C6980[] = "QA_End";
char D_800C6988[] = "f_time1";
char D_800C6990[] = "f_time2";
char D_800C6998[] = "EndRestart";
char D_800C69A4[] = "GameMode";
char D_800C69B0[] = "PlayingBonus";
char D_800C69C0[] = "NbPlayers";
char D_800C69CC[] = "ChampSeason";
char D_800C69D8[] = "SeasonFinished";
char D_800C69E8[] = "ChampFinished";
char D_800C69F8[] = "QuickArcadeFinished";
char D_800C6A0C[] = "IsReplay";
char D_800C6A18[] = "Score_results";
char D_800C6A28[] = "Score_empty";
char D_800C6A34[] = "Score_EndRace";
char D_800C6A44[] = "Score_Top5";
char D_800C6A50[] = "Score_Champ";
Tab36_3 D_800C6A5C = {{1, 6, 7}};
Tab36_3 D_800C6A68 = {{4, 10, 12}};
Tab36_3 D_800C6A74 = {{13, 20, 21}};
Tab36_5 D_800C6A80 = {{4, 10, 12, 8, 9}};
Tab36_5 D_800C6A94 = {{13, 20, 21, 2, 5}};
char D_800C6AA8[] = "DEMO";
// chunk_37's Mr3PlaceOnGrid copies it
char D_800C6AB0[] = "n_motoX";

/* chunk_37's head (docs/matching/issue-38-langimg-chunk37.md) */

extern "C" {
struct Vec37 {
    int x;
    int y;
    int z;
};
struct Mat37 {
    short m[3][3];
    Vec37 t; // 0x14
};
// A bike's body (a Cobjet subclass)
struct Body37 {
    u8 m_00[0x34];
    Mat37 *m_34;
    u8 m_38[0x2C];
    Vec37 m_64;   // where it is
    SVECTOR m_70; // how it's turned
    Vec37 m_78;
    u8 m_84[0x19C];
    struct Hist37 *m_220;
};
// A node of a grid, 0x38 bytes
struct Node37 {
    u8 m_00[0x38];
};
struct Grid37 {
    u8 m_00[4];
    Node37 *m_04;
};
// Where a body was: its node now and before, and its position
struct Hist37 {
    Node37 *m_00;
    Node37 *m_04;
    Vec37 m_08;
};
struct Name37 {
    int m_00;
    int m_04;
};
// A camera, 0x5C bytes (chunk_58's Cam58)
// An entry's bike, as chunk_37 reads it (race.h's RaceEntry::m_bike is its base, RaceEntryX)
#define BIKE37(e) ((Body37 *)(e)->m_bike)
// What HudListAddText_37 returns
struct Spr37 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x34];
    int m_3C;
    short m_40;
    short m_42;
    int m_44;
    u8 m_48[2];
    short m_4A;
};
// An entry of the run's list at 0x1E40
struct Ent37 {
    u8 m_00[2];
    s8 m_02;
    u8 m_03[5];
    u16 m_08; // its laps
    u8 m_0A[0x46];
    Ent37 *m_50; // the next
};
struct Snd37 {
    int m_00;
};

extern int D_800CB3C0;
// What func_8008280C returns: its flags, and the same as a word
struct Pic37 {
    u8 m_00[8];
    int m_08;
    u16 m_0C;
};
extern int D_800D5F6C;
void func_80048CF4_37(CModuleMr3 *o, void *a, void *b, int c) asm("func_80048CF4");
Pic37 *func_8008280C(int l, int a, int b, int c);
extern int D_800C6AB0_37[] asm("D_800C6AB0"); // "n_motoX"
extern int D_800CB400;                        // a table of ints, declared small
extern int D_800CBD58[];                      // the fonts
extern int D_800CBD58_s asm("D_800CBD58");    // the same, small to cc1: one la
extern int gGameMode;
extern Snd37 gReplayPathPlayed_37 asm("gReplayPathPlayed");
extern Snd37 gReplayPathRecorded_37 asm("gReplayPathRecorded");
extern void *gHud;
extern int D_800C8C0C;
extern int gGameTrack;
extern int D_800D5F70_37 asm("D_800D5F70"); // four ints, declared small

int func_80086A38(int b, int i);
int ReplayPathHasRoom(Snd37 *s);
Snd37 *ReplayPathCopy(Snd37 *s, Snd37 *src);
void HudListRemoveId(void *c, int id);
Spr37 *HudListAddText_37(void *c, int a, int b, int d, int e, int f, int g) asm("HudListAddText");
void func_8005108C(RaceEntry *b, int a);
void func_80051094(RaceEntry *b);
void MotoReset(Body37 *s);
void func_80064608(Body37 *s, CModuleMr3 *o);
void func_800634BC(Body37 *s, Grid37 *g);
int CollSurfaceFindFace(Grid37 *g, Vec37 *v, int a, int b);
void func_80061250(RaceEntry *b);
void SfxBikeReset(int n, RaceEntry *b);
Ent37 *func_8007142C_37(TrackSections *l, int i) asm("func_8007142C");
void *func_80070D98_37(Ent37 *e, int i) asm("func_80070D98");
int func_80071464(TrackSections *l, short *i, short *j, Vec37 *pos, int *dist, int b, int c, int d,
                  void *e);
Body37 *CobjetListFind_37(int l, const char *name, int len) asm("CobjetListFind");
void CobjetSetRotationZYX_37(Body37 *o, SVECTOR *rot, Vec37 *pos) asm("CobjetSetRotationZYX");
void func_8005B788(CModuleMr3 *o);
void func_8005BC94(CModuleMr3 *o, RaceEntry *b);
int Mr3Text(CModuleMr3 *o, int i);
void func_8005C594(void);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_37(CModuleMr3 *o, short *v);
// The race's settings (what Mr3SetupRace is given)
struct Cfg37 {
    u8 m_00[4];
    int m_04, m_08, m_0C;
};
// One of chunk_51's objects (0x194 bytes)
extern void *gSkidMarks;
extern int D_800C6518[], D_800C6534[], D_800C6550[], D_800C656C[], D_800C6588[], D_800C65A4[],
    D_800C65C0[], D_800C65DC[], D_800C65F8[], D_800C6630[], D_800C6668[], D_800C6684[],
    D_800C66A0[], D_800C66BC[];
int Mr3SetupRace(CModuleMr3 *o, Cfg37 *c);
}

static inline int func_8005B788_count(Race *r, int kind) {
    int n = 0;
    RaceEntry *end = &r->m_entries[0];
    RaceEntry *p = &r->m_entries[4];

    do {
        if (((u32)p->m_flags >> 6) & 1 && (int)(p->m_flags << 26) >> 27 == kind) {
            n++;
        }
    } while (p-- != end);
    return n;
}

void func_8005B788(CModuleMr3 *o) {
    int i1 = 0;
    int i2 = 0;
    int n = 0;
    int n1 = func_8005B788_count(o->m_race, 1);
    int n2 = func_8005B788_count(o->m_race, 2);
    int k;

    if (n2 > 0) {
        do {
            (&D_800D5F70_37)[n++] = o->m_race->m_1E26[i2++];
        } while (--n2);
    }
    if (n1 > 0) {
        do {
            (&D_800D5F70_37)[n++] = o->m_race->m_1E24[i1++];
        } while (--n1);
    }
    k = 4 - n;
    if (k > 0) {
        do {
            (&D_800D5F70_37)[n++] = -1;
        } while (--k >= 0);
    }
}

static inline void VecCopy37(Vec37 *d, Vec37 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

// A matrix copied as three groups of words, each group loaded before it is stored: the
// rotation in 3 and 2 words, the translation in 3
static inline void MatCopy37(Mat37 *d, Mat37 *s) {
    int *dw = (int *)d;
    int *sw = (int *)s;

    {
        int a = sw[0];
        int b = sw[1];
        int c = sw[2];

        dw[0] = a;
        dw[1] = b;
        dw[2] = c;
    }
    {
        int a = sw[3];
        int b = sw[4];

        dw[3] = a;
        dw[4] = b;
    }
    {
        int a = sw[5];
        int b = sw[6];
        int c = sw[7];

        dw[5] = a;
        dw[6] = b;
        dw[7] = c;
    }
}

void Mr3ResetEntry(CModuleMr3 *o, RaceEntry *b, int n, int k) {
    Body37 *s;
    int j;

    if ((((u32)b->m_flags >> 6) & 1) == 0) {
        func_8005108C(b, 0);
        return;
    }
    func_80051094(b);
    func_8005108C(b, 1);
    b->m_04 = -1;
    b->m_lap = -1;
    b->m_flags &= ~0x80;
    b->m_42 = o->m_race->m_sections.m_104;
    b->m_10 = -3;
    b->m_14 = -1;
    b->m_18 = -1;
    if (!o->m_304) {
        b->m_41 = -1;
    }
    b->m_0E = 0;
    for (j = 0; j < 8; j++) {
        o->m_race->m_lapTimes[n][j] = -1;
    }
    s = BIKE37(b);
    Mr3PlaceOnGrid(o, b, n, k);
    if ((int)(b->m_flags << 26) >> 27 == 1) {
        MotoReset(s);
    } else if ((int)(b->m_flags << 26) >> 27 == 2) {
        func_80064608(s, o);
    }
    Mr3PlaceBike(o, n);
    if (!(o->m_race->m_00 & 0x3C)) {
        func_8005BC94(o, b);
        b->m_3E = -0x7FFF;
        b->m_3C = 0;
    }
    func_800634BC(s, (Grid37 *)o->m_C6C);
    if ((int)(b->m_flags << 26) >> 27 == 1) {
        Node37 *nd = 0;
        Vec37 v = s->m_64;
        Grid37 *g = (Grid37 *)o->m_C6C;
        Hist37 *h;
        int i = CollSurfaceFindFace(g, &v, 0, 0);

        if (i != -1) {
            nd = &g->m_04[i];
        }
        h = s->m_220;
        h->m_04 = h->m_00;
        h->m_00 = nd;
        VecCopy37(&h->m_08, &v);
    }
    func_80061250(b);
    SfxBikeReset(n, b);
    TrackPlaceBike(o->m_3EC, n, o, 1);
}

void Mr3PlaceOnGrid(CModuleMr3 *o, RaceEntry *b, int n, int k) {
    Body37 *s = BIKE37(b);
    Body37 *f;
    char name[8];

    if (b->m_flags & 1) {
        name[0] = 0;
        *(Name37 *)name = *(Name37 *)D_800C6AB0_37;
        name[6] = k + '0';
        name[7] = 0;
        f = CobjetListFind_37(o->m_74, name, 7);
        if (f) {
            MatCopy37(s->m_34, f->m_34);
        }
    }
    VecCopy37(&s->m_64, &s->m_34->t);
    s->m_70 = ((SVECTOR *)o->m_398)[k];
    CobjetSetRotationZYX_37(s, &s->m_70, &s->m_64);
    VecCopy37(&s->m_78, &s->m_64);
}

void func_8005BC94(CModuleMr3 *o, RaceEntry *b) {
    short i;
    int done;
    void *e;

    if (o->m_race->m_sections.m_count > 0) {
        done = 0;
        b->m_20 = -1;
        i = 0;
        while (!done && i < o->m_race->m_sections.m_count) {
            b->m_22 = 1;
            e = func_80070D98_37(func_8007142C_37(&o->m_race->m_sections, i), b->m_22 - 1);
            if (func_80071464(&o->m_race->m_sections, &i, &b->m_22, &BIKE37(b)->m_64, &b->m_1C, 1,
                              (b->m_20 << 16) | b->m_22, 1, e)) {
                b->m_20 = i;
                b->m_24 = i;
                b->m_26 = b->m_22;
                done = 1;
                b->m_45 = func_8007142C_37(&o->m_race->m_sections, i)->m_02 == -1;
            }
            i++;
        }
    }
}

void Mr3KeepGhost(CModuleMr3 *o) {
    Race *r = o->m_race;
    RaceEntry *b;
    int k;

    if (r->m_00 & 0x102) {
        b = 0;
        if (r->m_1E24[0] >= 0) {
            b = &r->m_entries[r->m_1E24[0]];
        }
        k = r->m_placeOf[r->m_1E2B[0]];
        if (b->m_flagBytes[1] == 3) {
            if (!gReplayPathPlayed_37.m_00 || ReplayPathHasRoom(&gReplayPathPlayed_37) || k > 0) {
                ReplayPathCopy(&gReplayPathPlayed_37, &gReplayPathRecorded_37);
            }
        }
    }
}

static inline RaceEntry *Bike37At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

void Mr3ShowGhost(CModuleMr3 *o) {
    int i;
    RaceEntry *b;

    if (o->m_race->m_00 & 0x102) {
        if (gReplayPathPlayed_37.m_00) {
            for (i = 0; i < 1; i++) {
                b = Bike37At(o->m_race, o->m_race->m_1E2B[i]);
                b->m_flags |= 0x40;
            }
        } else {
            for (i = 0; i < 1; i++) {
                b = Bike37At(o->m_race, o->m_race->m_1E2B[i]);
                b->m_flags &= ~0x40;
            }
        }
    }
    RacePanelSetRacers(gRacePanel, o);
}

// v holds the -1 stored at 0x44 and the other arm's j (the permuter's): a -1 written there, or
// through a local set only once, is CSE'd with the one k is compared with and kept in a saved
// register; the original loads it again.
int Mr3ShowFinish(CModuleMr3 *o, RaceEntry *e) {
    int v;
    int k = e->m_43;

    if (k != -1) {
        int t = e->m_flagBytes[1];
        int j = e->m_41;

        if (t == 4) {
            int a = Mr3Text(o, 6);
            Spr37 *p;

            HudListRemoveId(gHud, k + 3);
            p = HudListAddText_37(gHud, o->m_C4[k], a, 0x800000, 0x50, 0xFFFFFF, k + 3);
            if (p) {
                p->m_4A = 0x11;
                p->m_40 = 8;
                v = -1;
                p->m_42 = 0;
                p->m_44 = v;
                p->m_04 = 0;
                p->m_3C = 0x110;
            }
        } else if (t == 3) {
            v = j;
            Mr3ShowPlace(o, v, k);
        }
    }
    return 0;
}

void Mr3HidePlaces(CModuleMr3 *o) {
    int i;

    for (i = 2; i >= 0; i--) {
        Mr3HidePlace(o, i);
    }
}

void Mr3ShowPlace(CModuleMr3 *o, u32 i, int k) {
    Screen *t;

    if (i < 3 && k != -1) {
        t = ScreenListGet(&DisplayTableGetDisplay(&gDisplayTable, o->m_display)->m_screens,
                          o->m_C4[k]);
        o->m_3C4.vz = (o->m_3C4.pad * *(int *)((u8 *)&D_800CB400 + (i << 2))) >> 12;
        if (o->m_race->m_00 == 2) {
            o->m_3C4.vx = t->m_innerW >> 3;
        } else {
            o->m_3C4.vx = (t->m_innerW - o->m_3C4.vz) >> 1;
        }
        o->m_3D4.vx = o->m_3C4.vx + (o->m_3C4.vz >> 1);
        o->m_3CC.vz = o->m_3D4.vz = o->m_3C4.vx + o->m_3C4.vz + 2;
        func_80086350(&o->m_3B8[i], &o->m_3BC);
        func_800863CC(&o->m_3B8[i], &o->m_3C4, 1000);
        o->m_3B8[i].m_5A = o->m_C4[k];
        o->m_3B8[i].m_1C.vx = o->m_3CC.vx;
        o->m_3B8[i].m_1C.vy = o->m_3CC.vy;
        o->m_3B8[i].m_24.vx = o->m_3D4.vx;
        o->m_3B8[i].m_24.vy = o->m_3D4.vy;
        o->m_3B8[i].m_1C.vz = o->m_3CC.vz;
        o->m_3B8[i].m_1C.pad = o->m_3CC.pad;
        o->m_3B8[i].m_24.vz = o->m_3D4.vz;
        o->m_3B8[i].m_24.pad = o->m_3D4.pad;
    }
}

void Mr3HidePlace(CModuleMr3 *o, u32 i) {
    if (i < 3) {
        func_800863CC(&o->m_3B8[i], &o->m_3BC, 500);
        o->m_3B8[i].m_1C.vx = o->m_3B8[i].m_14.vx;
        o->m_3B8[i].m_1C.vy = o->m_3B8[i].m_14.vy;
        o->m_3B8[i].m_24.vx = o->m_3CC.vx;
        o->m_3B8[i].m_24.vy = o->m_3CC.vy;
        o->m_3B8[i].m_1C.vz = o->m_3B8[i].m_14.vz;
        o->m_3B8[i].m_1C.pad = o->m_3B8[i].m_14.pad;
        o->m_3B8[i].m_24.vz = o->m_3CC.vz;
        o->m_3B8[i].m_24.pad = o->m_3CC.pad;
    }
}

void Mr3ClearPlace(CModuleMr3 *o, int i) {
    o->m_3B8[i].m_5A = -1;
}

int Mr3Text(CModuleMr3 *o, int i) {
    int r = 0;

    if (i != -1) {
        r = func_80086A38(D_800C8C0C, ((u16 *)o->m_37C)[i]);
    }
    return r;
}

int Mr3TrackName(CModuleMr3 *o, int i) {
    int r = 0;

    switch (i) {
    case 0:
        r = Mr3Text(o, 0x39);
        break;
    case 1:
        r = Mr3Text(o, 0x3A);
        break;
    case 2:
        r = Mr3Text(o, 0x3B);
        break;
    case 3:
        r = Mr3Text(o, 0x3C);
        break;
    case 4:
        r = Mr3Text(o, 0x3D);
        break;
    case 5:
        r = Mr3Text(o, 0x3E);
        break;
    case 6:
        r = Mr3Text(o, 0x3F);
        break;
    case 7:
        r = Mr3Text(o, 0x40);
        break;
    case 8:
        r = Mr3Text(o, 0x41);
        break;
    case 9:
        r = Mr3Text(o, 0x42);
        break;
    case 10:
        r = Mr3Text(o, 0x43);
        break;
    case 11:
        r = Mr3Text(o, 0x44);
        break;
    case 12:
        r = Mr3Text(o, 0x45);
        break;
    case 13:
        r = Mr3Text(o, 0x46);
        break;
    case 14:
        r = Mr3Text(o, 0x47);
        break;
    case 15:
        r = Mr3Text(o, 0x48);
        break;
    case 16:
        r = Mr3Text(o, 0x49);
        break;
    case 17:
        r = Mr3Text(o, 0x4A);
        break;
    }
    return r;
}

void func_8005C594(void) {
    int i;

    if (++D_800CB3C0 == 1) {
        i = 100;
        while (i--) {
        }
        i = 100;
        while (i--) {
        }
    }
}

void MatRotationSV_37(CModuleMr3 *o, short *v) {
    MatRotation((MATRIX *)o, v[0], v[1], v[2]);
}

/* The file's .sbss (0x800CB3A0-0x800CB3C8; docs/data_map.md, ".bss"), under names of their own
 * so the order is theirs: the music picked (an int; the 0x18 bytes after it nothing reads),
 * D_800CB3BC (chunk_30 and chunk_32 read it too), func_8005C594's users count, D_800CB3C4 (and
 * chunk_35). chunk_36 and chunk_36b, the same file's, are objects of their own (their flags). */
extern "C" {
int D_800CB3A0_def[7] asm("D_800CB3A0");
int D_800CB3BC_def asm("D_800CB3BC");
int D_800CB3C0_def asm("D_800CB3C0");
int D_800CB3C4_def asm("D_800CB3C4");
}
