#include "common.h"
#include "mulshift.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/motobase.h"
#include "match.h"
#include "langimg/gamestate.h"
#include "langimg/bike.h"
#include "langimg/track.h"
#include "langimg/cockpit.h"

/* A bike's state, the race's bikes (docs/matching/issue-32-langimg-chunk31.md) */

extern "C" {
// A virtual destructor called with 3 (destroy and free)
#define VDELETE31(p) \
    ((void (*)(void *, int))((VtEntry *)(p)->m_vtable)[1].m_func)( \
        (char *)(p) + ((VtEntry *)(p)->m_vtable)[1].m_delta, 3)
// CName::Set(const char *)
void CName_Set31(MotoBase *o, const char *s) asm("Set__5CNamePCc");
extern int *gTrackTypes;
extern short
    D_800C6724; // the channels at the box's corners (eight; a scalar for its address in one register)
}

// A matrix's translation set, all three loads first
static inline void SetTrans31(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void VecCopyL31(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The race's tables reset. */
void RaceResetTimes(Race *r) {
    int i;
    int j;

    for (i = 0; i < 5; i++) {
        r->m_byPlace[i] = -1;
        r->m_placeOf[i] = -1;
        r->m_1E26[i] = -1;
        for (j = 0; j < 8; j++) {
            r->m_lapTimes[i][j] = (u32)-1;
        }
        if (!gRace->m_304) {
            for (j = 0; j < 8; j++) {
                r->m_F4[i][j] = (u32)-1;
                r->m_194[i] = -1;
            }
        }
        {
            // The loop's pointer is the race at the row (r + i * 0x40), 0x1A8 added for the pairs.
            char *row = (char *)r + i * 0x40;

            for (j = 0; j < 8; j++) {
                ((RaceSplit *)(row + 0x1A8))[j].m_time = -1;
                ((RaceSplit *)(row + 0x1A8))[j].m_lap = 0;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        r->m_1E14[i] = -1;
        r->m_1E1C[i] = -1;
    }
    r->m_1E3A = 0;
    r->m_1E10 = 0;
    r->m_racing = 0;
    r->m_1DF4 = -1;
    r->m_replayFlags = 0;
}

/* qsort's comparisons: the words without their low bits */
int RaceCompareDown(int *a, int *b) {
    int x = *a & ~7;
    int y = *b & ~7;

    return y - x;
}

int RaceCompareUp(int *a, int *b) {
    return (*a & ~7) - (*b & ~7);
}

// The mode is read into an int and compared as a u8 (the original's andi 0xFF before the
// tests of 3, 4 and 1). The lists are indexed by their counts (a[na++], b[nb++]): the first
// list's address is then a giv set after the loop's others (the original's addiu $s4 after
// $t3 and $fp; *pa++ from a pointer set in the loop's init came before them) and the second's
// a hoisted invariant spilled after the givs (0x70). The last loops reuse i for each bike's
// index (the original's $s1, i's register, which gives i, the lap and the first list's
// pointer their saved registers); the lap is read as one sum, the loop's steps k first. The
// point's -1 is tested as a short (else CSE stores the -1 constant's register, not the
// point's). The division's dividend is read into d before it is shifted (the original's $a3),
// and mode 3's value or'd into a variable of its own (the shift stays in $v0, the or in $v1).
/* The race's order: the bikes racing (by lap, then by where they are on
 * their segment), the ones of mode 4, then the others by distance, each
 * group sorted, into m_2C and each bike's place into m_40. */
void RaceSortPlaces(Race *r, int unused) {
    int a[5];
    int b[5];
    int c[5];
    u32 na, nb, nc;
    int i;
    int f4, f30;
    int *p;
    int (*cmp)(int *, int *);
    RaceEntry *k;

    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    memset(c, 0, sizeof(c));
    na = 0;
    nc = 0;
    nb = 0;
    f4 = r->m_00 & 0xC;
    f30 = r->m_00 & 0x30;
    for (i = 0, k = r->m_entries; i < 5; k++, i++) {
        r->m_placeOf[i] = -1;
        if (((u32)k->m_flags >> 6) & 1) {
            int m = k->m_flagBytes[1]; // its mode (RaceEntrySetMode)

            if ((u8)(m - 1) < 2) {
                if (!f4 && !f30) {
                    int lap = k->m_lap + 1;
                    TrackSection *e = TrackSectionAt(&r->m_sections, k->m_20);

                    if (e) {
                        register int n asm("$5") = k->m_22; // the original's $a1
                        int q = e->m_02;

                        if ((short)n == -1) {
                            a[na++] = (lap << 29) | i;
                            k->m_lapProgress = n;
                        } else if (q == -1) {
                            a[na++] = (lap << 29) | i;
                            k->m_lapProgress = -2;
                        } else if (k->m_pastLine >= 0) {
                            register int s asm("$6") = TrackSectionPoint(e, n)->m_0C * 4; // its $a2
                            int d = k->m_pastLine;

                            d = (d << 12) / s;

                            if (d >= 0x1000) {
                                d = 0xFFF;
                            }
                            RaceEntryLapProgress((Race *)r, (RaceEntry *)k, e, d);
                            a[na++] = (lap << 29) | (k->m_18 << 3) | i;
                        }
                    }
                }
            } else if ((u8)m == 3) {
                int v, w;

                if (f30) {
                    v = k->m_points << 3;
                } else {
                    v = k->m_time << 3;
                }
                w = v | i;
                c[nc++] = w;
            } else if ((u8)m == 4 || (u8)m == 1) {
                b[nb++] = (k->m_time << 3) | i;
            }
        }
    }
    if (f30) {
        cmp = RaceCompareDown;
    } else {
        cmp = RaceCompareUp;
    }
    r->m_racing = 0;
    if (na >= 2) {
        qsort(a, na, 4, (int (*)(const void *, const void *))RaceCompareDown);
    }
    if (nb >= 2) {
        qsort(b, nb, 4, (int (*)(const void *, const void *))RaceCompareDown);
    }
    if (nc >= 2) {
        qsort(c, nc, 4, (int (*)(const void *, const void *))cmp);
    }
    for (p = c; nc; nc--) {
        i = *p++ & 7;
        r->m_placeOf[i] = r->m_racing;
        r->m_byPlace[r->m_racing++] = i;
    }
    for (p = a; na; na--) {
        i = *p++ & 7;
        r->m_placeOf[i] = r->m_racing;
        r->m_byPlace[r->m_racing++] = i;
    }
    for (p = b; nb; nb--) {
        i = *p++ & 7;
        r->m_placeOf[i] = r->m_racing;
        r->m_byPlace[r->m_racing++] = i;
    }
}

/* Where o is along its segment: the segment's start plus its length times the fraction, plus d.
 * The segment's number in a local (t's loaded first, compared second), the distance into it
 * taken in place, the divisor in a local. */
void RaceEntryLapProgress(Race *t, RaceEntry *o, TrackSection *s, int d) {
    int n = s->m_pointCount;
    int k = s->m_02;
    u32 f;
    int p;
    int a;

    if (n >= 2) {
        u32 pos = o->m_22;
        int seg = t->m_sections.m_gates[0].m_sec;

        if (o->m_20 == seg) {
            u32 start = t->m_sections.m_gates[0].m_pt;

            if (pos >= start) {
                pos -= start;
                f = (pos << 11) / (n - start);
            } else {
                k = t->m_sections.m_10B;
                f = (pos << 11) / start;
            }
        } else {
            f = (pos << 11) / (n - 1);
        }
    } else {
        f = 0x800;
    }
    o->m_lapProgress = t->m_sections.m_84[k] + MULSHIFT(f, t->m_sections.m_44[k], 11);
    p = o->m_lapProgress + MULSHIFT(d, t->m_sections.m_44[k] / s->m_pointCount, 12);
    a = o->m_3E;
    o->m_lapProgress = p;
    o->m_14 = p;
    if (a != -0x7FFF) {
        int q = t->m_14 + o->m_3C;

        o->m_18 = (a << 18) / q + (d << 6) / q;
    }
}

// A bike's flags word
struct Bits31 {
    unsigned m_0 : 1;
    int m_mode : 5;
    unsigned m_live : 1;
};

/* Each bike's mode from the table, then its slot: bikes in mode 1 by the
 * race's kind, the other live ones in the first free slots. */
void RaceSetupSeats(Race *r, Arg38 *c) {
    int slot[16];
    int i, j;

    for (i = 4; i >= 0; i--) {
        RaceEntry *b = &r->m_entries[i];
        Bits31 f;

        slot[i] = -1;
        RaceEntrySetMode(b, 0);
        f = *(Bits31 *)&b->m_flags;
        f.m_mode = (&gGameLastSeat)[i - 4].m_kind;
        f.m_live = (u32)f.m_mode != 0;
        *(Bits31 *)&b->m_flags = f;
        if (((b->m_flags << 26) >> 27) == 1) {
            if (r->m_00 == 8 || r->m_00 == 32 || gGameMode == 3) {
                j = i;
            } else if (gGameMode == 1) {
                j = i == 0 ? 4 : 0;
            } else {
                j = (s8)(&gGameLastSeat)[i - 4].m_colour; // read signed (lb)
            }
            b->m_08 = j;
            slot[j] = i;
        }
    }
    for (i = 4, j = 0; i >= 0; i--) {
        RaceEntry *b = &r->m_entries[i];

        if (((u32)b->m_flags >> 6) & 1) {
            if (((b->m_flags << 26) >> 27) != 1) {
                while (j < 8 && slot[j] != -1) {
                    j++;
                }
                b->m_08 = j;
                slot[j++] = i;
            }
        }
    }
}

// How many bikes of the kind are in the race
static inline int Count31(Race *r, int kind) {
    int n = 0;
    RaceEntry *end = &r->m_entries[0];
    RaceEntry *p = &r->m_entries[4];

    do {
        if (((u32)p->m_flags >> 6) & 1) {
            if (((p->m_flags << 26) >> 27) == kind) {
                n++;
            }
        }
    } while (p-- != end);
    return n;
}

/* Each bike's slot: the first two from a table when that many bikes are in mode 1. */
void RaceSetupSeatBikes(Race *r) {
    int i;

    for (i = 4; i >= 0; i--) {
        if (i < 2) {
            if (i < Count31(r, 1)) {
                (&gGameLastSeat)[i - 4].m_bike = (&D_800D5F68)[i - 4];
                goto done;
            }
        }
        (&gGameLastSeat)[i - 4].m_bike = i;
    done:
        r->m_entries[i].m_0A = i;
    }
}

/* The bikes' values at 0x0C saved to, or loaded from, a table. */
void RaceKeepPoints(Race *r, int load) {
    RaceEntry *b = r->m_entries;
    int i = 0;

    if (load) {
        for (; i < 5; i++) {
            b->m_points = (&gGamePoints)[i];
            b++;
        }
    } else {
        for (; i < 5; i++) {
            (&gGamePoints)[i] = b->m_points;
            b++;
        }
    }
}

static inline void VecZero31(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

/* An object of a kind made, placed and named, with its five parts. */
MotoBase *RaceMakeBike(void *a, const char *name, int kind) {
    MotoBase *o = 0;
    Vector3 v;
    SVECTOR r;

    VecZero31(&v);
    r.vx = 0;
    r.vy = 0;
    r.vz = 0;
    switch (kind) {
    case -1:
    case 0:
        break;
    case 2:
        o = (MotoBase *)MotoAiInit((MotoAi *)operator new(0x49C));
        break;
    case 1:
    case 3:
        o = MotoHumainInit((CobjetMotoHumain *)operator new(0x5D4));
        break;
    }
    if (o) {
        CobjetSetLods((Cobjet *)o, (int)&v, (int)&r, 0);
        VecCopyL31(&o->m_pos, &v);
        *(SVECTOR *)&o->m_rx = r;
        CobjetSetRotationXYZ((Cobjet *)o, (SVECTOR *)&o->m_rx, &o->m_pos);
        CName_Set31(o, name);
        (&o->m_bodyColl)[0] = CollPosInit((CollPos *)operator new(0x20));
        (&o->m_bodyColl)[1] = CollPosInit((CollPos *)operator new(0x20));
        (&o->m_bodyColl)[2] = CollPosInit((CollPos *)operator new(0x20));
        (&o->m_bodyColl)[3] = CollPosInit((CollPos *)operator new(0x20));
        (&o->m_bodyColl)[4] = CollPosInit((CollPos *)operator new(0x20));
        o->m_flags = (o->m_flags | 0x10002) & ~4;
    }
    return o;
}

/* The bikes' objects made and named, each listed by its mode; "Moto X" too. */
void RaceMakeBikes(Race *r) {
    char name[32];
    RaceEntry *b = r->m_entries;
    int i;

    r->m_1E2C = 0;
    r->m_1E30 = 0;
    r->m_1E34 = 0;
    for (i = 0; i < 2; i++) {
        r->m_1E24[i] = -1;
    }
    {
        // The byte array walked by a pointer, its -1 set before the loop.
        s8 none = -1;
        s8 *p;

        for (i = 0, p = r->m_1E2B; i >= 0; i--) {
            *p-- = none;
        }
    }
    for (i = 0; i < 5; i++) {
        r->m_1E26[i] = -1;
    }
    for (i = 0; i < 5; i++, b++) {
        if (((u32)b->m_flags >> 6) & 1) {
            sprintf(name, "Moto %d", i + 1);
            b->m_info = (RaceInfo *)r->m_0C;
            b->m_bike = RaceMakeBike(r, name, (b->m_flags << 26) >> 27);
            if (b->m_bike) {
                int mode = (b->m_flags << 26) >> 27;

                if (mode == 1) {
                    r->m_1E24[r->m_1E2C] = i;
                    RaceEntrySetTeam(b, r->m_1E2C);
                    r->m_1E2C++;
                } else if (mode == 3) {
                    r->m_1E2B[r->m_1E30] = i;
                    RaceEntrySetTeam(b, r->m_1E30 + 2);
                    r->m_1E30++;
                } else if (mode == 2) {
                    r->m_1E26[r->m_1E34] = i;
                    RaceEntrySetTeam(b, r->m_1E34 + 4);
                    r->m_1E34++;
                }
            } else {
                b->m_flags &= ~0x40;
            }
        }
    }
    if (r->m_1E2C && r->m_00 == 0x40) {
        MotoBase *d = RaceMakeBike(r, "Moto X", 2);

        r->m_ghostBike = d;
        if (d) {
            d->m_44 = 1;
        }
    }
}

void RaceFreeBikes(Race *r) {
    int i;
    RaceEntry *b = r->m_entries;

    i = 0;
    while (i < 5) {
        if (b->m_bike) {
            VDELETE31(b->m_bike);
            b->m_bike = 0;
        }
        ShadowFree(&b->m_shadows);
        ShadowFree(&b->m_C8);
        i++;
        b++;
    }
    if (r->m_ghostBike) {
        VDELETE31(r->m_ghostBike);
        r->m_ghostBike = 0;
    }
}

/* A bike's lap passed to the race's lap data, in a race of kind 3. */
int RaceEntryRecord(Race *r, int k) {
    int res = 0;

    if (r->m_record && r->m_kind == 3) {
        RaceEntry *b = &r->m_entries[k];

        if (((u32)b->m_flags >> 6) & 1) {
            u8 st = ((u8 *)b)[1];

            if (st != 4 && st != 0) {
                int t;
                void *q;

                if (r->m_record->m_lowFirst) {
                    t = r->m_lapTimes[k][b->m_lap];
                } else {
                    t = b->m_points;
                }
                q = (void *)b->m_4C;
                res = RecordTableSetOne(r->m_record, t, (char *)q, -1, b->m_index);
                if (res && r->m_1E39) {
                    r->m_1E39 = 1;
                }
            }
        }
    }
    return res;
}

int RaceTrackKind(int i) {
    return RaceKindOfType(gTrackTypes[i]);
}

int RaceKindOfType(int k) {
    int r = 0;

    switch (k) {
    case 0:
        break;
    case 1:
        r = 1;
        break;
    case 5:
        r = 3;
        break;
    case 6:
        r = 4;
        break;
    case 2:
        r = 2;
        break;
    case 3:
        r = 5;
        break;
    case 7:
        r = 6;
        break;
    }
    return r;
}

int RaceComparePoints(int *a, int *b) {
    int x = *a & ~15;
    int y = *b & ~15;

    return y - x;
}

void RaceClearRanking(Race *b) {
    int i;

    for (i = 4; i >= 0; i--) {
        b->m_18[i] = -1;
    }
}

/* The bikes that are in, ordered by their value at 0x0C. */
void RaceRankByPoints(Race *r) {
    int n = 0;
    int i;

    RaceClearRanking(r);
    for (i = 4; i >= 0; i--) {
        if (((u32)r->m_entries[i].m_flags >> 6) & 1) {
            r->m_18[n++] = i | (r->m_entries[i].m_points << 8);
        }
    }
    if (n >= 2) {
        qsort(r->m_18, n, 4, (int (*)(const void *, const void *))RaceComparePoints);
    }
    for (i = n - 1; i >= 0; i--) {
        r->m_18[i] &= 0xF;
    }
}

int RaceRankOf(Race *b, int k) {
    int i = 4;
    int *p = &b->m_18[4];

    for (; i >= 0; i--) {
        if (*p-- == k) {
            goto found;
        }
    }
    return -1;
found:
    return i;
}

void RaceEntrySetCockpit(RaceEntry *b, CModuleMr3 *c) {
    if (((b->m_flags << 26) >> 27) == 1) {
        b->m_cockpit = c->m_cockpit;
    }
}

void RaceEntrySetMode(RaceEntry *b, int v) {
    b->m_flagBytes[1] = v;
}

void RaceEntryClearState(RaceEntry *b) {
    b->m_18B = 0;
    b->m_324 = 0;
    b->m_327 = -1;
    b->m_34 = 0;
    b->m_curPose = 0;
    b->m_318 = 0;
}

void RaceEntrySetTeam(RaceEntry *b, int k) {
    b->m_team = k;
    if (k == -1) {
        b->m_name = 0;
        b->m_4C = 0;
    } else {
        b->m_name = gTeams[k].m_name;
        b->m_4C = (int)&gTeams[k].m_record;
    }
}

void RaceEntryUpdateCockpit(RaceEntry *b) {
    if (b->m_320) {
        CockpitUpdate((Cockpit *)b->m_cockpit, b);
    }
}

// A vector turned by a matrix and moved by its translation, whose address is taken after the turn
// (into *tr, for the caller's later uses)
static inline void Turn31(MATRIX *r, Vector3 **tr, Vector3 *in, Vector3 *w, Vector3 *out) {
    VecRotate(r, in, w);
    *tr = (Vector3 *)r->t;
    VecAdd(w, *tr);
    VecCopyL31(out, w);
}

static inline void SetAll31(Vector3 *v, int k) {
    v->vx = v->vy = v->vz = k;
}

// The model's frame: the basis transposed, times its matrix
static inline void Frame31(MATRIX *m, MATRIX *t, MATRIX *r, MATRIX *p, Vector3 *tr) {
    MatInverse(t, m);
    MatMul(t, r, p);
    VecRotateGte(tr, (Vector3 *)p->t);
    VecAdd((Vector3 *)p->t, (Vector3 *)t->t);
}

// A corner put in the frame and added to the box
static inline void Corner31(Vector3 *c, MATRIX *p, Vector3 *v, Vector3 *lo, Vector3 *hi) {
    VecRotate(p, c, v);
    VecAdd(v, (Vector3 *)p->t);
    VecMin(lo, v);
    VecMax(hi, v);
}

/* A bike's box from its model's eight corners, put in the frame of its forward and up vectors;
 * out gets that frame. The corner table is a scalar for its address's one register ($s5), set
 * after the first call, and the translation's address is taken inside the first turn, after its
 * call, as the original's. */
void RaceEntryBox(RaceEntry *o, MATRIX *out, int pad) {
    int unused[16] UNUSED;
    int i;
    short *id;
    MATRIX r;
    Vector3 *tr;
    Vector3 u, w, x, v;
    MATRIX m, p, t;
    Vector3 *lo, *hi, *pw, *pv, *px;
    MATRIX *pm;
    int sh;

    r = o->m_crash.m_riderMatrix;
    r.t[0] = r.t[1] = r.t[2] = 0;
    VecSubTo(&u, &o->m_anim.m_chans[10].m_pos, &o->m_anim.m_chans[3].m_pos);
    i = 0;
    id = &D_800C6724;
    Turn31(&r, &tr, &u, &w, &u);
    u.vy = 0;
    VecNormalize(&u);
    pw = &w;
    w.vx = 0;
    pw->vy = 0x1000;
    w.vz = 0;
    pv = &v;
    px = &x;
    VecCross(pv, &u, pw);
    VecShrTo(px, pv, 12);
    m.m[0][0] = x.vx;
    m.m[0][1] = w.vx;
    m.m[0][2] = u.vx;
    m.m[1][0] = x.vy;
    m.m[1][1] = w.vy;
    m.m[1][2] = u.vy;
    m.m[2][0] = x.vz;
    m.m[2][1] = w.vz;
    m.m[2][2] = u.vz;
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    Frame31(&m, &t, &r, &p, tr);
    lo = &o->m_13C;
    hi = &o->m_148;
    SetAll31(lo, 0x7FFFFFFF);
    SetAll31(hi, 0x80000000);
    for (; i < 8; id++, i++) {
        Corner31(&o->m_anim.m_chans[*id].m_pos, &p, &v, lo, hi);
    }
    *out = m;
    pm = &o->m_crash.m_riderMatrix;
    {
        int tx = pm->t[0];
        int ty = pm->t[1];
        int tz = pm->t[2];

        out->t[0] = tx;
        out->t[1] = ty;
        out->t[2] = tz;
        v.vx = tx;
        v.vy = ty;
        v.vz = tz;
    }
    sh = 12 - o->m_anim.m_model->m_shift;
    VecShl(lo, sh);
    VecShl(hi, sh);
    o->m_13C.vx -= pad;
    o->m_13C.vy -= pad;
    o->m_13C.vz -= pad;
    o->m_148.vx += pad;
    o->m_148.vy += pad;
    o->m_148.vz += pad;
}

void RaceEntrySetPath(RaceEntry *b, RacePath *v) {
    b->m_544 = 0;
    b->m_540 = 0;
    VecCopyL31(&b->m_startPos, &b->m_bike->m_pos);
    b->m_startAngles = *(SVECTOR *)&b->m_bike->m_rx;
    b->m_path = v;
    b->m_560 = 0;
    b->m_564 = 1;
}

/* The end of the file's .data (0x800C6724): the channels at the box's corners,
 * a string nothing reads and a table nothing reads by name */
short D_800C6724_def[8] asm("D_800C6724") = {3, 10, 27, 28, 29, 30, 5, 7};
char gPathJoinFormat[] = "%s\\%s";
short D_800C673C[16] = {0x100, 0x138, 0x13C, 0x140, 0x144, 0x148, 0x14C, 0x150,
                        0x154, 0x170, 0x11C, 0x120, 0x124, 0x128, 0x12C, 0x130};
