#include "common.h"
#include "langimg/strutil.h"
#include "langimg/race.h"
#include "langimg/mr3.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-37-langimg-chunk36.md). */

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
// An entry's bike, as chunk_36 reads it (race.h's RaceEntry::m_bike is its base, RaceEntryX)
#define BIKE36(e) ((Body36 *)(e)->m_bike)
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
struct Sub36 {
    u8 m_00[0xA0];
    void *m_A0;
    u8 m_A4[0x8C];
    int m_130;
    u8 m_134[8];
    int m_13C;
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
void *func_80040178(Sub36 *o, void *h, const char *name, ...);
void func_80048CFC(CModuleMr3 *o);
void GameMenuOpenMenu(Sub36 *o, const char *name, int idx, int x);
void func_8004FFE4(Race *r, int a);
void GameMenuFillScore(Sub36 *o, Race *r);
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

int func_800593CC(CModuleMr3 *o, int x, RaceEntry *b) {
    if (b && (((u32)b->m_flags >> 6) & 1) && o->m_race->m_sections.m_count > 0) {
        Vec36 pos;
        Sec36 *sec;
        int pt, found, k;
        Sec36 *a, *c;

        found = 0;
        {
            Pose36 *ps = BIKE36(b)->m_34;
            int px = ps->m_14.x;
            int py = ps->m_14.y;
            int pz = ps->m_14.z;

            b->m_26 = b->m_22;
            b->m_24 = b->m_20;
            pt = b->m_22;
            pos.x = px;
            pos.y = py;
            pos.z = pz;
        }
        sec = func_8007142C(&o->m_race->m_sections, b->m_20);
        k = b->m_45;
        if (func_80071994(&o->m_race->m_sections, 1, &sec, &pt, &pos, &found, &k)) {
            b->m_1C = found;
            b->m_20 = sec->m_00;
            b->m_22 = pt;
            b->m_45 = k;
        }
        a = func_8007142C(&o->m_race->m_sections, b->m_20);
        c = func_8007142C(&o->m_race->m_sections, b->m_24);
        if (!b->m_189) {
            if (b->m_20 == b->m_24) {
                if (b->m_22 != b->m_26) {
                    b->m_bits.m_back = b->m_22 < b->m_26;
                    if (((u32)b->m_flags >> 7) & 1) {
                        if (func_80070E20(a, c) && (b->m_22 << 12) / a->m_08 < 0x333 &&
                            (b->m_26 << 12) / c->m_08 >= 0xCCD) {
                            b->m_bits.m_back = 0;
                        }
                    } else if (func_80070E20(a, c) && (b->m_26 << 12) / c->m_08 < 0x333 &&
                               (b->m_22 << 12) / a->m_08 >= 0xCCD) {
                        b->m_bits.m_back = 1;
                    }
                }
            } else if (c && a && a->m_02 < c->m_02) {
                b->m_bits.m_back = 0;
            }
        }
        func_80059960(o, x, b, a);
    }
    if (b->m_3E == -0x7FFF && b->m_20 != -1 && b->m_22 != -1) {
        int sec0, pt0;
        Sec36 *start, *e, *first;

        b->m_3C = 0;
        sec0 = o->m_race->m_sections.m_gates[0].m_sec;
        start = func_8007142C(&o->m_race->m_sections, sec0);
        pt0 = o->m_race->m_sections.m_gates[0].m_pt;
        e = func_8007142C(&o->m_race->m_sections, b->m_20);
        first = 0;
        if (sec0 == b->m_20) {
            if (b->m_22 >= pt0 && o->m_race->m_10->m_4E4) {
                b->m_3C += start->m_08 - (b->m_22 - pt0);
            } else {
                b->m_3C = pt0 - b->m_22;
            }
        } else {
            for (;;) {
                if ((e->m_04 >> 1) & 1) {
                    if (!first) {
                        first = e;
                    }
                    if (e == start) {
                        b->m_3C += o->m_race->m_sections.m_gates[0].m_pt + 1;
                        break;
                    }
                    b->m_3C += e->m_08;
                }
                e = e->m_50;
                if (e == first) {
                    break;
                }
            }
        }
        if (!o->m_race->m_10->m_4E4) {
            b->m_3E = -b->m_3C;
            b->m_3C = 0;
        } else {
            b->m_3E = 0;
        }
    }
    {
        int pt = b->m_22;
        int lpt = b->m_26;
        int sec = b->m_20;
        int lsec = b->m_24;

        if (pt != -1 && sec != -1 && lpt != -1 && lsec != -1) {
            Sec36 *a = func_8007142C(&o->m_race->m_sections, sec);
            Sec36 *c = func_8007142C(&o->m_race->m_sections, lsec);

            if (sec != lsec) {
                if (a->m_02 != -1 && c->m_02 != -1) {
                    if (c->m_02 < a->m_02) {
                        b->m_3E++;
                    } else if (a->m_02 < c->m_02) {
                        b->m_3E--;
                    }
                }
            } else if (a->m_02 != -1 && pt != lpt) {
                if (!lpt && a->m_08 >> 1 < pt) {
                    b->m_3E -= a->m_08 - pt;
                } else if (a->m_08 >> 1 < lpt && pt < a->m_08 >> 1) {
                    b->m_3E += pt + 1;
                } else {
                    b->m_3E += pt - lpt;
                }
            }
        }
    }
    return 0;
}

static inline void SetVec36(Vec36 *v, int x, int y, int z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline int Dot36(Vec36 *a, Vec36 *b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

void func_80059960(CModuleMr3 *o, int x, RaceEntry *b, void *l) {
    if (!o->m_304 && (o->m_488[b->m_43].b9) && b->m_43 != -1) {
        int ahead = 1;

        if (l) {
            void *e = func_80070D98(l, b->m_22);

            if (e && BIKE36(b)) {
                Vec36 v, d;
                Pose36 *p = BIKE36(b)->m_34;

                SetVec36(&v, p->m_04, p->m_0A, p->m_10);
                func_80070D54(e, &d);
                ahead = (u32)Dot36(&d, &v) >> 31;
            }
        }
        if (!(b->m_flagBytes[0] >> 7) || !ahead) {
            if (b->m_10 != -2) {
                int k = b->m_43;

                if (o->m_C74[k].m_48 == D_800C8A74[0]) {
                    // through a pointer: the index's offset plus the race, as the original adds them
                    ModuleVtEntry *v = &(o->m_C74 + k)->m_0C[5];

                    ((void (*)(void *))v->m_func)((char *)&o->m_C74[k] + v->m_delta);
                }
            }
        } else if (!b->m_189 && func_80063A5C(BIKE36(b)) >= 0 && (b->m_26 != 1 || b->m_22)) {
            func_80059B54(o, 1, b->m_43, 1500);
        }
    }
}

void func_80059B54(CModuleMr3 *o, int i, int s, int a) {
    Mr3Part *p = &o->m_C74[s];

    p->m_10 = o->m_3B0;
    p->m_14 = o->m_3B4;
    p->m_48 = D_800C8A70[i];
    p->m_38 = 0xFFFFFF;
    p->m_04 = a;
    p->m_3C = 0x10;
    HudListAdd(gHud, o->m_C4[s], p, 5);
}

int func_80059BE8(CModuleMr3 *o) {
    Race *r = o->m_race;

    if (!(r->m_00 & 3)) {
        int found, i;
        RaceEntry *b;

        found = 0;
        i = 0;
        b = r->m_entries;
        do {
            if ((((u32)b->m_flags >> 6) & 1) && (u32)(b->m_flagBytes[1] - 1) < 2) {
                int k = (int)(b->m_flags << 26) >> 27;

                if (k == 1 || k == 3 || o->m_race->m_1E38) {
                    found = 1;
                }
            }
            b++;
        } while (!found && ++i < 5);
        if (!found) {
            func_800557C4(o);
        }
    }
    return o->m_race->m_1E08 != 3 && o->m_race->m_1E08 != 4;
}

/* This file's .data (0x800C8A70) */
int D_800C8A70[1] = {-1};
int D_800C8A74[2] = {22, 23};
