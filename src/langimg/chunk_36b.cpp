#include "common.h"
#include "langimg/strutil.h"
#include "langimg/race.h"
#include "langimg/mr3.h"

/* chunk_36's func_80059CD4, built with -fno-gcse (GCC 2.91.66, -G8, split addresses;
 * docs/matching/issue-37-langimg-chunk36.md); chunk_36c goes on from func_80059ECC. */

extern "C" {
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
// The race's list at its 0x1E3C (race.h leaves it untyped)
#define LIST36(r) ((List36 *)(r)->m_1E3C)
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
int ChampionshipCurrent(void);
int ChampProgressCurrent(void);
int ChampAtLastRace(int a, int b);
int ChampAtLastStage(int a);
int func_8005A148(CModuleMr3 *o);

int sprintf(char *buf, const char *fmt, ...);
int HudListAdd(void *c, int a, Mr3Part *s, short b);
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

/* The run's list searched for each player's entry (the first entry tested, then the other four
 * counted down: a rotated `while` with an exit) and its value kept, then the step checked. The
 * chunk's -fno-gcse is for this search: with GCSE the list's address is kept across its join,
 * where the original reads it again. */
int func_80059CD4(CModuleMr3 *o) {
    int busy = 1;
    int r = 0;
    Race *run;

    if (o->m_B8->m_13C == 3 || o->m_B8->m_keys.m_found != -1) {
        if (!(o->m_race->m_00 & 0x3D)) {
            func_8004FFE4(o->m_race, o->m_304);
        }
        GameMenuFillScore(o->m_B8, o->m_race);
        run = o->m_race;
    } else {
        run = o->m_race;
        busy = 0;
        if (run->m_1E39 == 1) {
            int k;

            for (k = 1; k >= 0; k--) {
                Ent36 *found = 0;
                Ent36 *e = LIST36(run)->m_04;
                int n = 5;

                while (e->m_08 != k) {
                    if (!--n) {
                        goto none;
                    }
                    e++;
                }
                found = e;
            none:
                if (!found) {
                    e = &LIST36(run)->m_40;
                    if (e->m_08 == k) {
                        found = e;
                    }
                }

                if (found) {
                    D_800C9EE0[k].m_08 = found->m_04;
                    run = o->m_race;
                }
            }
        }
    }
    if (run->m_1E08 == 7 || run->m_1E08 == 5) {
        Step36 *st = func_80052120((void *)o->m_494);

        if (!busy && st) {
            if ((u32)(st->m_00 - 2) < 3) {
                st->m_04 = -1;
            } else if (st->m_00 == 10) {
                HudListRemoveId(gHud, 3);
                HudListRemoveId(gHud, 4);
            }
        }
        r = func_80051EA4((void *)o->m_494, o);
    }
    return r || busy;
}
