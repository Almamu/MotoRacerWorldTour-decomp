#include "common.h"
#include "langimg/strutil.h"
#include "langimg/race.h"
#include "langimg/track.h"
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
// An entry of D_800C9EE0's table (20 bytes)
struct Rec36 {
    u8 m_00[8];
    int m_08;
    u8 m_0C[8];
};

extern int D_800C8A70[];
extern void *gHud;
extern Rec36 *D_800C9EE0;
extern int D_800C8A74[]; // not small: its address split, as the original loads it
int func_80063A5C(Body36 *b);

int HudListAdd(void *c, int a, Mr3Part *s, short b);
void func_800557C4(CModuleMr3 *o);

int func_80071994(void *track, int deep, TrackSection **pe, int *pi, Vec36 *x, int *pr, int *pflag);
int func_800593CC(CModuleMr3 *o, int x, RaceEntry *b);
void func_80059960(CModuleMr3 *o, int x, RaceEntry *b, TrackSection *l);
void func_80059B54(CModuleMr3 *o, int i, int s, int a);
int func_80059BE8(CModuleMr3 *o);
}

int func_800593CC(CModuleMr3 *o, int x, RaceEntry *b) {
    if (b && (((u32)b->m_flags >> 6) & 1) && o->m_race->m_sections.m_count > 0) {
        Vec36 pos;
        TrackSection *sec;
        int pt, found, k;
        TrackSection *a, *c;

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
        sec = TrackSectionAt(&o->m_race->m_sections, b->m_20);
        k = b->m_45;
        if (func_80071994(&o->m_race->m_sections, 1, &sec, &pt, &pos, &found, &k)) {
            b->m_1C = found;
            b->m_20 = sec->m_id;
            b->m_22 = pt;
            b->m_45 = k;
        }
        a = TrackSectionAt(&o->m_race->m_sections, b->m_20);
        c = TrackSectionAt(&o->m_race->m_sections, b->m_24);
        if (!b->m_189) {
            if (b->m_20 == b->m_24) {
                if (b->m_22 != b->m_26) {
                    b->m_bits.m_back = b->m_22 < b->m_26;
                    if (((u32)b->m_flags >> 7) & 1) {
                        if (TrackSectionIsBehind(a, c) && (b->m_22 << 12) / a->m_08 < 0x333 &&
                            (b->m_26 << 12) / c->m_08 >= 0xCCD) {
                            b->m_bits.m_back = 0;
                        }
                    } else if (TrackSectionIsBehind(a, c) && (b->m_26 << 12) / c->m_08 < 0x333 &&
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
        TrackSection *start, *e, *first;

        b->m_3C = 0;
        sec0 = o->m_race->m_sections.m_gates[0].m_sec;
        start = TrackSectionAt(&o->m_race->m_sections, sec0);
        pt0 = o->m_race->m_sections.m_gates[0].m_pt;
        e = TrackSectionAt(&o->m_race->m_sections, b->m_20);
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
            TrackSection *a = TrackSectionAt(&o->m_race->m_sections, sec);
            TrackSection *c = TrackSectionAt(&o->m_race->m_sections, lsec);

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

static inline void SetVec36(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline int Dot36(Vector3 *a, Vector3 *b) {
    return a->vx * b->vx + a->vy * b->vy + a->vz * b->vz;
}

void func_80059960(CModuleMr3 *o, int x, RaceEntry *b, TrackSection *l) {
    if (!o->m_304 && (o->m_488[b->m_43].b9) && b->m_43 != -1) {
        int ahead = 1;

        if (l) {
            TrackPathPoint *e = TrackSectionPoint(l, b->m_22);

            if (e && BIKE36(b)) {
                Vector3 v, d;
                Pose36 *p = BIKE36(b)->m_34;

                SetVec36(&v, p->m_04, p->m_0A, p->m_10);
                TrackPointDir(e, &d);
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
