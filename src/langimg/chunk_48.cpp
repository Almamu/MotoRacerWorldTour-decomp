#include "common.h"
#include "psyq.h"
#include "match.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/race.h"
#include "langimg/plane.h"
#include "langimg/mr3.h"

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecShlToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShlTo");

/* The game's code built with GCC 2.91.66, -G8, split addresses: the AI's groups along the track
 * and their pool of entries. One original file (docs/source_files.md): the old chunk_48 and
 * chunk_49, which reads chunk_48's tables; its data is those tables, its .sbss two normals.
 * (docs/matching/issue-49-langimg-chunk48.md, docs/matching/issue-50-langimg-chunk49.md) */

extern "C" {
// An entry's flags
struct Flag48 {
    int m_00;
    int m_04;
    u8 m_08[0x2C];
    MATRIX *m_34; // its place
    u8 m_38[0xF];
    s8 m_47;  // a colour, 0 to 2
    int m_48; // its colour, RGB
};
// A track's point: its kind in the low 3 bits at 4
struct Pt48 {
    int m_00;
    s8 m_04;
};
// A track's object, 0xCC bytes
// A vector with its padding, 16 bytes
struct Vec4_48 {
    long vx, vy, vz, pad;
};
struct Obj48 {
    int m_00;
    int m_04;
    Vector3 m_08;
    MATRIX m_14;
    int m_34;
    int m_38;
    int m_3C;
    int m_40;
    int m_44;
    int m_48;
    int m_4C[10]; // the time to each point
    int m_74;
    int m_78;
    int m_7C;
    int m_80;
    Flag48 *m_84;
    Flag48 *m_88;
    Flag48 *m_8C;
    Flag48 *m_90;
    u8 m_94[0x18];
    struct Pt48 *m_AC; // the point it's on
    struct Pt48 *m_B0;
    Vector3 m_B4;
    u8 m_C0[0xC];
};
// A bike, 0x568 bytes (chunk_38's Bike38)
struct Def48;
// What an object is set up from
struct Src48 {
    u8 m_00[0x3C];
    int m_3C;
    u8 m_40[0x10];
    int m_50;
};
struct Def48 {
    u8 m_00[0x10C];
    int m_10C;
    u8 m_110[0xE4];
    int m_1F4;
    int m_1F8;
    u8 m_1FC[0xC];
    int m_208;
};
// A group of the run's bikes and its objects
struct Group48 {
    int m_00;
    int m_04; // a random seed
    int m_08;
    int m_0C; // how many bikes
    int m_10;
    RaceEntry *m_14[5];
    int m_28;
    int m_2C;
    int m_30; // how many objects
    Obj48 *m_34;
    int m_38;
    int m_3C;
    int m_40;
    int m_44;
    int m_48;
    u8 m_4C[4];
    int m_50;
};

// The time read as a struct's field: func_80072A3C's load then may alias the object's stores and
// stays above them, as the original's (read as a plain int, GCC schedules it after them).
struct Box48 {
    int m_00;
};
extern Box48 gTimerGameTimeBox __asm__("gTimerGameTime");
extern int D_800C872C; // tables, declared small (chunk_37's case)
extern int D_800C84EC;
extern int D_800C860C;
extern int D_800C845C;
extern int D_800C8470;
extern int D_800C849C;
extern int D_800C8714;
extern int D_800C8484;
extern int D_800C8504; // each point's next, 11 per kind
void *TrackSectionPoint(TrackSection *e, int i);
int TrackPointAhead(void *a, Vector3 *p);

void *memset(void *d, int c, unsigned int n);
int abs(int x);

TrackSection *TrackSectionAt(TrackSections *l, int i);
int TrackSectionFirst(TrackSection *e);
int TrackSectionLast(TrackSection *e);
int func_80071464(TrackSections *l, short *sec, short *pt, int a, int *dist, s8 step, int x, int f,
                  int end);
int TrackSectionWalk(TrackSection *e, int pt, int a, int *dist, int step, int f, int end, int hi,
                     int lo);
int func_800716A0(TrackSections *l, short *sec, short *pt, int a, int *dist, int dir, int x);
void func_80071E1C(Obj48 *o);
void func_800728E0(Obj48 *o, Src48 *q, int unused, int k, Def48 *t, int a, int n, Obj48 **prev,
                   int id, int b, int c);
void func_80072A3C(Obj48 *o, int k, int a, int n, Obj48 **prev, Src48 *q, int c);
// The pool's functions (the old chunk_49's, below) as this part calls them, under second
// names: their definitions take the pool's types (docs/decomp.md, "Renaming")
int func_8007351C_48(Group48 *g, int k) asm("func_8007351C");
void func_80073AA0_48(Group48 *g, int k, int *x, int *y) asm("func_80073AA0");
int func_80073C2C_48(Group48 *g, int x, int y, int c, int a, int b, int d, int e,
                     int f) asm("func_80073C2C");
Obj48 *func_8007345C_48(Group48 *g, Group48 *h) asm("func_8007345C");
int func_800731EC(Group48 *g, int k, Def48 *t, int c, int side);
int func_80071994(void *o, int deep, TrackSection **pe, int *pi, Vector3 *x, int *pr, int *pflag);
void func_80072D00(Obj48 *o);
void func_80071ED8(Obj48 *o, Group48 *g, int c);
int func_80074270_48(Group48 *g, RaceEntry *b, int c) asm("func_80074270");
void func_80072ED4(Group48 *g, int c);
void func_80072D80(Obj48 *o);
void func_80072DA0(Group48 *g, Race *r);
}

TrackSection *TrackSectionAt(TrackSections *l, int i) {
    TrackSection *p = l->m_sections;
    TrackSection *r = 0;

    if (p && i != -1) {
        r = &p[i];
    }
    return r;
}

/* A walk of step points from point *pt of section *sec, through TrackSectionWalk, into the next
 * or previous sections when it runs off one end (func_800716A0); *sec and *pt updated. 0 (and
 * *dist the largest) when it ends nowhere. */
int func_80071464(TrackSections *l, short *sec, short *pt, int a, int *dist, s8 step, int x, int f,
                  int end) {
    int r = 0;
    int lo = -1;
    int hi = -1;

    if (x != -1) {
        lo = x & 0xFFFF;
        hi = (u32)x >> 16;
    }
    if (*pt != -1) {
        TrackSection *e = TrackSectionAt(l, *sec);
        int k = *pt;

        if (e) {
            k = TrackSectionWalk(e, k, a, dist, step, f, end, hi, lo);

            if (k != -1) {
                if (k == 0) {
                    if (step <= 0) {
                        *pt = 0;
                        if (func_800716A0(l, sec, pt, a, dist, 0, x)) {
                            r = 1;
                        } else {
                            r = *dist > 0;
                        }
                    } else {
                        *pt = 0;
                        r = 1;
                    }
                } else if (k == e->m_08 - 1 && step >= 0) {
                    *pt = k;
                    if (func_800716A0(l, sec, pt, a, dist, 1, x)) {
                        r = 1;
                    } else {
                        short *n = &e->m_58.m_section->m_id;
                        short cs, cp;

                        cp = 0;
                        cs = *n;
                        if (n) {
                            if (func_800716A0(l, &cs, &cp, a, dist, 0, x) && *dist >= 0) {
                                *pt = cp;
                                *sec = cs;
                                r = 1;
                            }
                        } else {
                            r = *dist >= 0;
                        }
                    }
                } else {
                    *pt = k;
                    r = 1;
                }
            }
        }
    }
    if (!r) {
        *dist = 0x7FFFFFFF;
    }
    return r;
}

// A candidate point: its section, its distance and the point
struct Cand48 {
    int sec;
    int dist;
    int pt;
};

static inline void Clear48(Cand48 *c) {
    int j;

    for (j = 0; j < 16; j++) {
        c[j].sec = -1;
        c[j].dist = 0x7FFFFFFF;
        c[j].pt = -1;
    }
}

// r and ends are declared after the first call: both cross the later calls, so sched1 may move
// their sets above this one, and as the last insns expanded they come out after l's copy into $fp,
// which sched2's tie keeps (r's 1 after the addu, as the original's). Declared first, they stay
// at the block's top (group D28c). The original's two loads before the init loop that nothing
// reads (x into $t2, -1 into $v1) are kept by the KEEP_LIVEs below, the -1 pinned to $v1
// (unpinned it takes $t1); no plainer source found gives them (group D28b).
int func_800716A0(TrackSections *l, short *sec, short *pt, int a, int *dist, int dir, int x) {
    Cand48 c[16];
    short cs, cp;
    TrackSection *e = TrackSectionAt(l, *sec);
    int r = 1;
    int ends = 0;
    TrackSection::TrackSectionLink *k;
    int i, best, min;
    int w;
    int end;
    int step; // an int, narrowed at the call (the original's sll/sra of the -1 or 1)

    // Workaround: the original's dead loads of x and -1 before the init loop
    KEEP_LIVE(x);
    {
        register int m asm("$3") = -1;
        KEEP_LIVE(m);
    }
    Clear48(c);
    switch (dir) {
    case 0:
        k = &e->m_60;
        break;
    case 1:
        k = &e->m_58;
        break;
    }
    w = 0;
    for (; k; k = k->m_00) {
        if (k->m_section) {
            TrackSection *n;

            cs = k->m_section->m_id;
            n = TrackSectionAt(l, cs);
            switch (dir) {
            case 0:
                end = TrackSectionFirst(e);
                step = -1;
                cp = n->m_08 - 1;
                break;
            case 1:
                end = TrackSectionLast(e);
                cp = 0;
                step = 1;
                break;
            }
            if (func_80071464(l, &cs, &cp, a, &c[w].dist, step, x, 1, end)) {
                c[w].sec = cs;
                c[w].pt = cp;
                ends = TrackSectionAt(l, cs)->m_02 != -1;
            }
            w++;
        }
    }
    best = -1;
    min = 0x7FFFFFFF;
    for (i = 0; i < 16; i++) {
        if (c[i].dist >= 0 && c[i].sec != -1 && c[i].dist < min) {
            if (!ends || TrackSectionAt(l, c[i].sec)->m_02 != -1) {
                min = c[i].dist;
                best = i;
            }
        }
    }
    if (best != -1) {
        *sec = c[best].sec;
        *pt = c[best].pt;
        *dist = c[best].dist;
    } else {
        r = 0;
    }
    return r;
}

int func_80071994(void *o, int deep, TrackSection **pe, int *pi, Vector3 *x, int *pr, int *pflag) {
    int found = 0;
    int last = 0;
    TrackSection *e = *pe;
    int t;

    do {
        int r = TrackPointAhead(TrackSectionPoint(e, *pi), x);

        *pr = r;
        if (r < 0) {
            goto back;
        }
        (*pi)++;
        last = r;
        t = *pr;
    } while (t >= 0 && *pi < e->m_08);
    if (t < 0) {
    back:
        if (--(*pi) < 0) {
            if (e->m_02 == -1) {
                found = 1;
                *pi = 0;
                *pr = 0;
            } else if (deep) {
                TrackSection *p = e->m_54;
                int n = p->m_08 - 1;

                if (func_80071994(o, 0, &p, &n, x, pr, pflag)) {
                    e = p;
                    found = 1;
                    *pi = n;
                }
            }
        } else {
            *pr = last;
            found = 1;
        }
    } else {
        (*pi)--;
        found = 1;
        if (e->m_02 == -1) {
            *pflag = 1;
            e = e->m_50;
            e = e->m_54;
            *pi = e->m_08 - 1;
            *pr = TrackPointAhead(TrackSectionPoint(e, *pi), x);
        } else if (deep) {
            TrackSection *p = e->m_50;
            int n = 0;
            int save = *pr;

            if (func_80071994(o, 0, &p, &n, x, pr, pflag)) {
                e = p;
                *pi = n;
            } else {
                *pr = save;
            }
        }
    }
    *pe = e;
    return found;
}

extern "C" {
void TrackPointEdges(void *a, Vector3 *f, Vector3 *b);
// Two local statics' guards and the statics, the planes' normals (their constructors empty,
// so only the guards are set). The normals are declared small, so their addresses are one la
// each (with split addresses the second guard's delay slot takes the lui)
extern int D_800C8454, D_800C8458;
extern int D_800CB850, D_800CB860;
int TrackPointsAround(Vector3 p, void *a, void *b);
}

static inline Vector3 *SetVec48(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

static inline void CopyVec48(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Whether p lies between two sections a and b: in front of a's start and behind b's, and
 * inside the planes through their front and back points, upright along the sections. */
int TrackPointsAround(Vector3 p, void *a, void *b) {
    Vector3 f1, b1, f2, b2;
    Vector3 d1, d2, n1, n2;
    int r = 0;

    if (TrackPointAhead(a, &p) >= 0 && TrackPointAhead(b, &p) < 0) {
        TrackPointEdges(a, &f1, &b1);
        TrackPointEdges(b, &f2, &b2);
        {
            Vector3 t;
            Vector3 c;
            Vector3 u;
            Vector3 u2;

            VecSubTo(&t, &f2, &f1);
            CopyVec48(&d1, &t);
            VecSubTo(&t, &b2, &b1);
            CopyVec48(&d2, &t);
            VecNormalize(&d1);
            VecNormalize(&d2);
            VecCross(&c, &d1, SetVec48(&u, 0, 0x1000, 0));
            VecShlToV(&t, &c, 2);
            CopyVec48(&n1, &t);
            VecCross(&c, &d2, SetVec48(&u2, 0, 0x1000, 0));
            VecShlToV(&t, &c, 2);
            CopyVec48(&n2, &t);
        }
        {
            Plane p1;
            Plane p2;

            PlaneInit(&p1);
            PlaneInit(&p2);
            if (!D_800C8454) {
                D_800C8454 = 1;
            }
            if (!D_800C8458) {
                D_800C8458 = 1;
            }
            p1.m_n = (Vector3 *)&D_800CB850;
            PlaneSet(&p1, &n1, &f1);
            if (PlaneDistXZ(&p1, &p) <= 0) {
                p2.m_n = (Vector3 *)&D_800CB860;
                PlaneSet(&p2, &n2, &b1);
                r = PlaneDistXZ(&p2, &p) >= 0;
            }
        }
    }
    return r;
}

static inline void ZeroVec48(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

// The identity, row by row (the diagonal first, then the row's others and its translation)
static inline void IdentMat48(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][2] = 0x1000;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

// Each row of the identity set in turn: with the three 0x1000s first, local alloc gave the 0x1000
// the register the original keeps 0xCDCDCDCD in.
void func_80071E1C(Obj48 *o) {
    ZeroVec48(&o->m_08);
    o->m_00 = 0xCDCDCDCD;
    o->m_04 = 0xCDCDCDCD;
    IdentMat48(&o->m_14);
    o->m_34 = 0xCDCDCDCD;
    o->m_38 = 0xCDCDCDCD;
    o->m_3C = 0xCDCDCDCD;
    o->m_48 = 0xCDCDCDCD;
    o->m_44 = 0xCDCDCDCD;
    memset(o->m_4C, 0xCD, 0x2C);
    o->m_78 = 0xCDCD;
    o->m_7C = 7;
    o->m_80 = 0;
    o->m_40 = 0;
    func_80072D00(o);
}

static inline void VecCopyL48(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

extern "C" {
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
int CollPosMove(Pt48 **p, Vector3 *v);
}

static inline int Enter48(Obj48 *o) {
    if (o->m_78 == 3) {
        o->m_04++;
        return 1;
    }
    return 1;
}

static inline void RotY48(MATRIX *r, int sn, int cs) {
    r->m[1][1] = 0x1000;
    r->m[0][1] = r->m[1][0] = 0;
    r->m[1][2] = r->m[2][1] = 0;
    r->t[0] = r->t[1] = r->t[2] = 0;
    // sn stored, then negated in place for m[2][0] after the cosine's stores: the original's
    // one register for sn and -sn (group D49)
    r->m[0][2] = sn;
    sn = -sn;
    r->m[2][2] = cs;
    r->m[0][0] = cs;
    r->m[2][0] = sn;
}

static inline void RotZ48(MATRIX *r, int sn, int cs) {
    r->m[2][2] = 0x1000;
    r->m[0][2] = r->m[2][0] = 0;
    r->m[1][2] = r->m[2][1] = 0;
    r->m[1][1] = cs;
    r->m[0][0] = cs;
    r->m[0][1] = -sn;
    r->m[1][0] = sn;
}

static inline void MulRot48(MATRIX *o, MATRIX *r, MATRIX *m) {
    MatMul(o, r, m);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)m->t);
    VecAdd((Vector3 *)m->t, (Vector3 *)o->t);
    *o = *m;
}

// The same, giving m's translation a register of its own after the rotation and returning it, for
// func_80071ED8's second product (group D46). A workaround: t pinned to the original's $s2 (group
// D49). Unpinned, it was the block's busiest call-crossing local and took $s0, which pushed the
// sine table and its + 2 to $s1 and $s2 (the original's $s0 and $s1); the pin also keeps the copy
// that CSE otherwise folds back into the frame address (an OPAQUE did that before).
static inline long *MulRot48a(MATRIX *o, MATRIX *r, MATRIX *m) {
    register long *t asm("$18");

    MatMul(o, r, m);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)m->t);
    t = m->t;
    VecAdd((Vector3 *)t, (Vector3 *)o->t);
    *o = *m;
    return t;
}

// The same through m's translation given as mt
static inline void MulRot48m(MATRIX *o, MATRIX *r, MATRIX *m, long *mt) {
    MatMul(o, r, m);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)mt);
    VecAdd((Vector3 *)mt, (Vector3 *)o->t);
    *o = *m;
}

static inline void SetT48(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline int WrapHi48(int d, int len, int half) {
    while (half < d) {
        d -= len;
    }
    return d;
}

static inline int WrapLo48(int d, int len, int half) {
    while (d < -half) {
        d += len;
    }
    return d;
}

/* An object each frame: its run along the points' times stepped to now, its flags' visibility
 * and colour set from where it is, its speed eased toward its point's, then placed on the
 * track (a second point ahead when it's turning, the position eased between them) and its
 * matrix built from the direction, tilted by the turn. */
// Matched in group D49 (24 aligned to 0): m.t pinned in MulRot48a, RotY48's sine negated in place,
// and the second rotation's sine and cosine block locals of their own. Before, group D46: m.t in
// a saved register and r.t computed at each use, as the original; &r through a local passed to
// both products (&m computed at each call, as the original) took it from 77; the next point read
// in a variable of its own, from 90.
void func_80071ED8(Obj48 *o, Group48 *g, int c) {
    Track *tr = (Track *)c;

    if (!(o->m_80 & 1)) {
        return;
    }
    {
        int now = gTimerGameTime;
        int i, pos, a, b, col;
        Vec4_48 p, d, e, q, s, x;
        MATRIX r, m;
        int z;
        int *tab;

        if (o->m_80 & 8) {
            o->m_80 &= ~8;
            if (o->m_04 - g->m_3C > 0) {
                func_80072A3C(o, 1, 0x78000, 0, 0, (Src48 *)g, c);
            } else {
                func_80072A3C(o, 2, 0x78000, 0, 0, (Src48 *)g, c);
            }
            {
                int nx = *(int *)((u8 *)&D_800C8504 + ((o->m_7C * 11 + o->m_78) << 2));

                o->m_48 = gTimerGameTime;
                o->m_78 = nx;
            }
        }
        if (o->m_90) {
            o->m_90->m_04 &= ~2;
        }
        if (o->m_8C) {
            o->m_8C->m_04 &= ~2;
        }
        if (o->m_88) {
            o->m_88->m_04 &= ~2;
        }
        o->m_84->m_04 |= 2;
        for (i = 0; i < g->m_0C; i++) {
            int half = tr->m_lapLength >> 1;
            int dd = o->m_38 - ((Def48 *)g->m_14[i]->m_bike)->m_208;

            while (half < dd) {
                dd -= tr->m_lapLength;
            }
            while (dd < -half) {
                dd += tr->m_lapLength;
            }

            if (dd < g->m_44 && g->m_48 < dd) {
                o->m_80 &= ~2;
            }
        }
        while (o->m_48 < now) {
            int t;
            int ok;

            if (o->m_48 == -1) {
                break;
            }
            if (!Enter48(o)) {
                break;
            }
            o->m_44 = now;
            t = o->m_4C[o->m_78];
            o->m_48 = t != -1 ? now + t : t;
            o->m_78 = *(int *)((u8 *)&D_800C8504 + ((o->m_7C * 11 + o->m_78) << 2));
            if (o->m_78 == 6 || o->m_78 == 9) {
                o->m_04--;
            }
        }
        switch ((u32)o->m_78) {
        case 0:
            o->m_80 &= ~4;
            break;
        case 8:
            if (o->m_90) {
                o->m_90->m_04 |= 2;
            }
            break;
        case 2:
        case 3:
        case 4:
            if (o->m_88) {
                o->m_88->m_04 |= 2;
            }
            break;
        case 10:
            if (o->m_90) {
                o->m_90->m_04 |= 2;
            }
        case 9:
            if (o->m_88) {
                o->m_88->m_04 |= 2;
            }
        case 5:
        case 6:
            if (o->m_8C) {
                o->m_8C->m_04 |= 2;
            }
            break;
        }
        if (now & 0x100) {
            if (o->m_8C) {
                o->m_8C->m_04 &= ~2;
            }
            if (o->m_88) {
                o->m_88->m_04 &= ~2;
            }
        }
        tab = &D_800C872C;
        if (o->m_78 == 0) {
            int t = tab[o->m_04 - g->m_3C];
            int v = o->m_34;
            int step = (g->m_00 * 0x7000) >> 12;

            if (t < v) {
                if (step < v - t) {
                    o->m_34 = v - step;
                    if (o->m_90) {
                        o->m_90->m_04 |= 2;
                    }
                } else {
                    o->m_34 = t;
                }
            } else if (step < t - v) {
                o->m_34 = v + step;
            } else {
                o->m_34 = t;
            }
        } else if (o->m_78 == 10) {
            o->m_34 -= (g->m_00 * 0x1E000) >> 12;
            if (o->m_34 < 0) {
                o->m_34 = 0;
            }
        }
        pos = o->m_38;
        pos += (o->m_34 * g->m_00) >> 12;
        if (pos < 0) {
            pos += tr->m_lapLength;
        }
        if (tr->m_lapLength < pos) {
            pos -= tr->m_lapLength;
        }
        z = 0;
        TrackSeek(tr, o->m_38, pos, (Vector3 *)&p, (Vector3 *)&d, &z, (int *)o, o->m_04);
        o->m_38 = pos;
        switch (o->m_78) {
        case 3:
            o->m_3C = ((now - o->m_44) << 12) / (o->m_48 - o->m_44);
            break;
        case 6:
        case 9:
            o->m_3C = ((o->m_48 - now) << 12) / (o->m_48 - o->m_44);
            break;
        default:
            o->m_3C = 0;
            break;
        }
        CollPosMove(&o->m_AC, (Vector3 *)&p);
        switch ((u32)o->m_AC->m_04 & 7) {
        case 7:
            col = 0x6A797E;
            break;
        case 6:
            col = 0x346A7C;
            break;
        default:
            col = 0x808080;
            break;
        }
        o->m_84->m_48 = col;
        if (o->m_88) {
            o->m_88->m_48 = col;
        }
        if (o->m_8C) {
            o->m_8C->m_48 = col;
        }
        if (o->m_90) {
            o->m_90->m_48 = col;
        }
        a = 0;
        b = 0;
        if (o->m_3C) {
            int sn = gSinCosTable[(o->m_3C >> 1) & 0xFFF][0];

            a = (sn * 17) >> 11;
            b = (sn * 81) >> 12;
            if (o->m_78 == 3) {
                a = -a;
                b = -b;
            }
            o->m_3C = (0x1000 - gSinCosTable[(o->m_3C >> 1) & 0xFFF][1]) >> 1;
            if (o->m_3C > 0x1000) {
                o->m_3C = 0x1000;
            } else if (o->m_3C < 0) {
                o->m_3C = 0;
            }
            TrackSeek(tr, o->m_38, pos, (Vector3 *)&q, (Vector3 *)&s, &z, (int *)o, o->m_04 + 1);
            VecSub((Vector3 *)&q, (Vector3 *)&p);
            VecMul((Vector3 *)&q, o->m_3C);
            VecShr((Vector3 *)&q, 12);
            VecAdd((Vector3 *)&p, (Vector3 *)&q);
        }
        o->m_14.m[0][2] = d.vx;
        o->m_14.m[1][2] = d.vy;
        o->m_14.m[2][2] = d.vz;
        q.vx = d.vz;
        q.vy = 0;
        q.vz = -d.vx;
        VecNormalize((Vector3 *)&q);
        o->m_14.m[0][0] = q.vx;
        o->m_14.m[1][0] = q.vy;
        o->m_14.m[2][0] = q.vz;
        VecCrossFix((Vector3 *)&x, (Vector3 *)&d, (Vector3 *)&q);
        VecNormalize((Vector3 *)&x);
        o->m_14.m[0][1] = x.vx;
        o->m_14.m[1][1] = x.vy;
        o->m_14.m[2][1] = x.vz;
        SetT48(&o->m_14, (Vector3 *)&p);
        VecCopyL48(&o->m_08, (Vector3 *)&p);
        {
            Flag48 *f = o->m_84;
            Vector3 *v = &o->m_08;

            f->m_34->t[0] = v->vx;
            f->m_34->t[1] = v->vy;
            f->m_34->t[2] = v->vz;
        }
        if (b) {
            int cs = gSinCosTable[b & 0xFFF][1];
            int sn = gSinCosTable[b & 0xFFF][0];
            long *mt;

            // &r passed to each product, so each inline's r->t is its own expression and computed
            // at each rotation, as the original (one pr for both: GCSE kept r.t in a saved
            // register, one too many for m.t's); m.t in a register from the first VecAdd on, as
            // the original's $s2 (group D46, 26 to 24 aligned with cs read first below)
            RotY48(&r, sn, cs);
            mt = MulRot48a(&o->m_14, &r, &m);
            {
                // Locals of their own, not the first rotation's cs and sn again (group D49, 13
                // to 0 aligned): with one pseudo for both rotations' cosines the two swapped
                // registers with the sines
                int c2 = gSinCosTable[a & 0xFFF][1];
                int s2 = gSinCosTable[a & 0xFFF][0];

                RotZ48(&r, s2, c2);
            }
            MulRot48m(&o->m_14, &r, &m, mt);
        }
    }
}

void func_800728E0(Obj48 *o, Src48 *q, int unused, int k, Def48 *t, int a, int n, Obj48 **prev,
                   int id, int b, int c) {
    int tab;
    int base;

    o->m_80 &= ~4;
    o->m_40 = b;
    base = t->m_1F8;
    o->m_04 = id;
    o->m_3C = 0;
    o->m_00 = base;
    if (k >= 0 && (k < 3 || k == 5)) {
        o->m_34 = *(int *)((u8 *)&D_800C872C + ((id - q->m_3C) << 2));
    } else {
        o->m_34 = a;
    }
    tab = *(int *)((u8 *)&D_800C84EC + (k << 2));
    if (!n) {
        o->m_38 = t->m_208 + *(int *)((u8 *)&D_800C860C + ((k * 11 + tab) << 2)) + q->m_50;
    } else {
        o->m_38 = prev[n - 1]->m_38 + *(int *)((u8 *)&D_800C860C + ((k * 11 + tab) << 2));
    }
    func_80072A3C(o, k, t->m_10C, n, prev, q, c);
}

/* An object's run along its kind's points timed: the time to each point by
 * the distances and the span, its first one from now; placed on the track
 * with prev, given a random colour. */
void func_80072A3C(Obj48 *o, int k, int a, int n, Obj48 **prev, Src48 *q, int c) {
    int now = gTimerGameTimeBox.m_00;
    int span;
    int i, j;
    int *t;

    o->m_78 = *(int *)((u8 *)&D_800C84EC + (k << 2));
    o->m_7C = k;
    o->m_80 |= 1;
    if (!n) {
        span = o->m_34;
    } else {
        span = o->m_34 - prev[n - 1]->m_34;
    }
    if (span <= 0) {
        span = 1;
    }
    i = o->m_78;
    j = *(int *)((u8 *)&D_800C8504 + ((i << 2) + ((k * 11) << 2)));
    t = o->m_4C;
    if (j != i) {
        int jj;
        do {
            jj = j;
            int d = *(int *)((u8 *)&D_800C860C + ((jj << 2) + ((k * 11) << 2))) -
                    *(int *)((u8 *)&D_800C860C + ((i << 2) + ((k * 11) << 2)));
            // the times' base read again: its copy in the preheader, as the original's
            int *u = o->m_4C;
            j = *(int *)((u8 *)&D_800C8504 + ((jj << 2) + ((k * 11) << 2)));
            *(int *)((u8 *)u + (i << 2)) = d * 1000 / span;
            i = jj;
        } while (j != jj);
    }
    *(int *)((u8 *)t + (j << 2)) = -1;
    o->m_44 = now;
    o->m_48 = now + *(int *)((u8 *)t + (o->m_78 << 2));
    if (prev) {
        Track *tr = (Track *)c;
        Group48 *g = (Group48 *)q;
        int pos = o->m_38;
        int z = 0;
        Vector3 v;
        MATRIX m;
        int col;

        if (pos < 0) {
            pos += tr->m_lapLength;
        }
        if (tr->m_lapLength < pos) {
            pos -= tr->m_lapLength;
        }
        TrackSeek(tr, pos, pos, &v, (Vector3 *)&m, &z, (int *)o, o->m_04);
        o->m_B0 = o->m_AC;
        o->m_AC = 0;
        VecCopyL48(&o->m_B4, &v);
        g->m_04 = g->m_04 * 214013 + 2531011;
        col = ((g->m_04 >> 16) & 0x7FFF) % 3;
        o->m_84->m_47 = col;
        if (o->m_88) {
            o->m_88->m_47 = col;
        }
        if (o->m_8C) {
            o->m_8C->m_47 = col;
        }
        if (o->m_90) {
            o->m_90->m_47 = col;
        }
    }
    o->m_84->m_04 |= 2;
}

void func_80072D00(Obj48 *o) {
    o->m_84->m_04 &= ~6;
    if (o->m_88) {
        o->m_88->m_04 &= ~6;
    }
    if (o->m_8C) {
        o->m_8C->m_04 &= ~6;
    }
    if (o->m_90) {
        o->m_90->m_04 &= ~6;
    }
}

void func_80072D80(Obj48 *o) {
    o->m_78 = 10;
    o->m_74 = 1000;
    o->m_48 = gTimerGameTime;
}

static inline RaceEntry *func_80072DA0_bike(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

void func_80072DA0(Group48 *g, Race *r) {
    if (g->m_2C) {
        int n, i, k;
        RaceEntry *b, *first;

        g->m_04 = 0x12345678;
        n = 0;
        g->m_00 = 0;
        g->m_08 = 1;
        first = r->m_entries;
        g->m_10 = 6;
        b = &r->m_entries[4];
        do {
            // The flags' bit 6 read unsigned (srl): this chunk's original has them as a u32
            if (((u32)b->m_flags >> 6) & 1) {
                n++;
            }
        } while (b-- != first);
        i = 0;
        k = 0;
        g->m_0C = n;
        g->m_28 = 1;
        if (n) {
            RaceEntry **p = g->m_14;

            do {
                b = func_80072DA0_bike(r, k++);
                if (((u32)b->m_flags >> 6) & 1) {
                    *p++ = b;
                    i++;
                }
            } while (i != g->m_0C);
        }
        for (i = 0; i < g->m_30; i++) {
            func_80071E1C(&g->m_34[i]);
        }
    }
}

/* A group each frame: its objects marked, one of its bikes picked at random
 * and objects spawned for it, the objects moved, those done reset. */
void func_80072ED4(Group48 *g, int c) {
    if (g->m_2C && gRace->m_race->m_1E08 != 2) {
        int i, k, keep;
        Def48 *d;

        g->m_00 = (gTimerFrameMs << 12) / 1000;
        for (i = 0; i < g->m_30; i++) {
            g->m_34[i].m_80 |= 2;
        }
        g->m_04 = g->m_04 * 214013 + 2531011;
        k = ((g->m_04 >> 16) & 0x7FFF) % g->m_0C;
        d = (Def48 *)g->m_14[k]->m_bike;
        keep = 0;
        if (d->m_10C <= D_800C872C || (g->m_14[k]->m_flagBytes[0] >> 7)) {
            keep = 1;
        }
        for (i = 0; i < g->m_0C; i++) {
            if (func_80074270_48(g, g->m_14[i], c) && k == i) {
                keep = 0;
            }
        }
        if (!d->m_1F4) {
            if (g->m_10 == 6) {
                g->m_04 = g->m_04 * 214013 + 2531011;
                g->m_10 = ((g->m_04 >> 16) & 0x7FFF) % 5;
            }
            if (func_800731EC(g, g->m_10, d, c, keep)) {
                g->m_10 = 6;
            }
        }
        for (i = 0; i < g->m_30; i++) {
            func_80071ED8(&g->m_34[i], g, c);
        }
        for (i = 0; i < g->m_30; i++) {
            if ((g->m_34[i].m_80 & 3) == 3) {
                g->m_34[i].m_80 &= ~3;
                func_80072D00(&g->m_34[i]);
            }
        }
    }
}

// A kind's i-th section (the kinds' table by bytes, its row and column added first)
#define KIND48(k, i) (*(int *)((u8 *)&D_800C849C + (((k) << 4) + ((i) << 2))))

int func_800731EC(Group48 *g, int k, Def48 *t, int c, int side) {
    int r = 0;

    if (g->m_2C) {
        int ok = func_8007351C_48(g, k);
        int n = *(int *)((u8 *)&D_800C845C + (k << 2));

        if (ok >= 2) {
            int seed = t->m_10C;
            int x, y, base;

            if (side) {
                g->m_50 = g->m_48 + 0x3C000;
            } else {
                g->m_50 = g->m_44 - 0x3C000;
            }
            func_80073AA0_48(g, k, &x, &y);
            base = t->m_208 + g->m_50;
            y += base;
            x += base;
            if (func_80073C2C_48(g, x, y, c, g->m_40, 1, 0, -1, -1)) {
                int v, i, span;
                Obj48 *buf[4];
                int *delay;

                {
                    int d = *(int *)((u8 *)&D_800C8470 + (k << 2)) - 1;

                    span = g->m_38 - d;
                }
                delay = &D_800C8714;
                g->m_04 = (g->m_04 * 214013 + 2531011) ^ seed;
                v = abs(g->m_04) % span + g->m_3C;
                for (i = 0; i < n; i++) {
                    Obj48 *o = func_8007345C_48(g, g);
                    u8 *ofs;

                    buf[i] = o;
                    ofs = (u8 *)&D_800C8484;
                    func_800728E0(o, (Src48 *)g, k, KIND48(k, i), t, delay[KIND48(k, i)], i, buf,
                                  v + *(int *)(ofs + (KIND48(k, i) << 2)), g->m_28, c);
                }
                g->m_28++;
                r = 1;
            }
        }
    }
    return r;
}

/* Was chunk_49: a pool of entries placed along the track, which reads the tables below */

void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)

/* A pool of entries and its owner (docs/matching/issue-50-langimg-chunk49.md) */

extern "C" {
// A rotation and a translation (GTE MATRIX)
// An entry, 0xCC bytes
struct Ent49 {
    int m_00;
    int m_04;     // its kind
    u8 m_08[0xC]; // its position
    union {
        short m_14[0x10]; // its matrix
        MATRIX m_mat;
    };
    int m_34;
    int m_38; // where it is along the track
    u8 m_3C[4];
    int m_40;
    u8 m_44[0x34];
    int m_78;
    u8 m_7C[4];
    int m_80; // bit 0: in use
    void *m_84;
    u8 m_88[0xC];
    int m_94; // its box: the largest x
    int m_98;
    int m_9C; // its speed; the largest z
    int m_A0; // the smallest x
    int m_A4;
    int m_A8; // the smallest z
    u8 m_AC[0x20];
};
struct Who49;
struct Pool49 {
    u8 m_00[0xC];
    int m_0C; // how many racers
    u8 m_10[4];
    struct Who49 *m_14[6]; // the racers
    int m_2C;
    int m_30; // how many
    Ent49 *m_34;
    int m_38; // how many rows
    int m_3C; // the first row
    u8 m_40[0xC];
    int m_4C; // the nearest an entry may be
};
struct Rng49 {
    int m_00;
    int m_04; // the seed
};
// Where a racer is on the track (at its model's 0x1B4)
struct Lnk49p {
    u8 m_00[0x40];
    int m_40; // its section
    int m_44; // its point
    u8 m_48[0xC];
};
struct Pos49 {
    u8 m_00[0x59];
    s8 m_59;
    u8 m_5A[0xA];
    int m_64[3]; // its position
    u8 m_70[0x9C];
    int m_10C; // its lap's length
    u8 m_110[0xA4];
    Lnk49p m_1B4; // where it is on the track
    int m_208;
    u8 m_20C[0x284];
    int m_490;
};
struct Who49 {
    u8 m_00[0x30];
    Pos49 *m_30;
    u8 m_34[0x155];
    s8 m_189;
};
// The track's tables by kind and section (indexed by bytes, as chunk_48's)
// How many sections per kind (16 of them). Declared const, so the loop reads it once, and
// with a size of 8 bytes or less, so GCC takes it for -G8 small data and adds the index
// before loading the table's address, as the original does (the address is still lui/addiu).
extern const int D_800C845C_49[2] asm("D_800C845C");
extern int D_800C849C; // the sections per kind, 4 each
extern int D_800C84EC; // each section's first point
extern int D_800C8504; // each point's next, 11 per section
extern int D_800C860C; // each point's distance, 11 per section
void func_80073AA0(void *g, int k, int *lo, int *hi);
Ent49 *func_8007345C(Pool49 *p, Rng49 *r);
int func_8007351C(Pool49 *p);
int func_800A6FA0(int a, int b, int c);
// func_80072D80 (above) as this part calls it
void func_80072D80_49(Ent49 *o, int f) asm("func_80072D80");
int func_80074270(Pool49 *g, Who49 *b, Track *c);
Ent49 *func_800741D8(Pool49 *p, int *best, Who49 *w, Track *t);
// a - b into out; declared returning nothing (as returning out, func_800736BC's registers differ)
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
void func_80073E54(Pool49 *p, Who49 *w, Track *t);
void func_80063C60(Pos49 *o, u8 *p, Vector3 *v, int a, int k, int b, int d);
void func_8007356C(Pool49 *p, Pos49 *w, Track *t);
int func_80073C2C(Pool49 *p, int lo, int hi, Track *t, int m, int racers, Ent49 *skip, int skipv,
                  int kind);
}
struct Ref49 {
    int m_00;
    u8 *m_04;
};
extern "C" {
Ref49 *CobjetGetModel(void *o);
void func_80062828(Who49 *w, Vector3 *at, Vector3 *push, int f);
void func_800736BC(Pool49 *p, Who49 *w);
}

/* A free entry picked at random (the C library's rand), the next free one from there. */
Ent49 *func_8007345C(Pool49 *p, Rng49 *r) {
    int n;
    int start;
    int i;
    Ent49 *b;

    r->m_04 = r->m_04 * 214013 + 2531011;
    start = (r->m_04 >> 16) & 0x7FFF;
    start = start % p->m_30;
    n = p->m_30;
    b = p->m_34;
    i = start;
    do {
        if ((&b[i])->m_80 & 1) {
            i++;
            if (i == n) {
                i = 0;
            }
        } else {
            return &b[i];
        }
    } while (start != i);
    return 0;
}

/* How many entries are free. */
int func_8007351C(Pool49 *p) {
    int i;
    int n = 0;

    for (i = 0; i < p->m_30; i++) {
        if (p->m_34[i].m_80 & 1) {
            continue;
        }
        n++;
    }
    return n;
}

/* Each entry in use ahead of w within the track: its heading passed to func_80063C60. */
void func_8007356C(Pool49 *p, Pos49 *w, Track *t) {
    int i;

    for (i = 0; i < p->m_30; i++) {
        Ent49 *e = &p->m_34[i];

        if (e->m_80 & 1) {
            int d = e->m_38 + e->m_9C * 2 - w->m_208;

            if (d < 0) {
                d += t->m_lapLength;
            }
            if (d >= t->m_lapLength) {
                d -= t->m_lapLength;
            }
            if (d > 0) {
                int speed = 0x14000;
                Vector3 v;
                short *m = e->m_14;
                int k = e->m_34;

                v.vx = m[2];
                v.vy = m[5];
                v.vz = m[8];
                VecMul(&v, k);
                VecShr(&v, 12);
                func_80063C60(w, e->m_08, &v, k, speed, 0, d);
            }
        }
    }
}

static inline void Copy49(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}
static inline void Copy49b(Vector3 *d, Ent49 *e) {
    d->vx = e->m_mat.t[0];
    d->vy = e->m_mat.t[1];
    d->vz = e->m_mat.t[2];
}

// Where ref's point is, by m
static inline void Place49(MATRIX *m, u8 *ref, Vector3 *v) {
    VecRotate(m, (Vector3 *)(ref + 8), v);
    VecAdd(v, (Vector3 *)m->t);
}

// Each entry in use near w: within its box, w is pushed away; ahead within reach, w's 0x490 set to 8.
void func_800736BC(Pool49 *p, Who49 *w) {
    int lim = 0x19000;
    int i;

    for (i = 0; i < p->m_30; i++) {
        Ent49 *e = &p->m_34[i];

        if (e->m_80 & 1) {
            u8 *ref = CobjetGetModel(e->m_84)->m_04;
            Vector3 pos, d1, d2;
            MATRIX mat;
            Vector3 v, dir;
            MATRIX *em;
            Pos49 *m;
            int dist;

            pos.vx = e->m_mat.t[0];
            pos.vy = e->m_mat.t[1];
            pos.vz = e->m_mat.t[2];
            m = w->m_30;
            VecSubToV(&d1, (Vector3 *)m->m_64, &pos);
            VecSubToV(&d2, (Vector3 *)m->m_64, &pos);
            dist = VecLength(&d2);
            if (dist < lim) {
                mat = e->m_mat;
                MatInvert(&mat);
                VecRotate(&mat, (Vector3 *)m->m_64, &d2);
                VecAdd(&d2, (Vector3 *)mat.t);
                em = &e->m_mat;
                Place49(em, ref, &v);
                if (!m->m_59) {
                    int hi = 0x400;
                    int lo = 0x400;
                    int ahead, c, lim2;

                    switch (e->m_78) {
                    case 3:
                        hi = 0x3000;
                        lo = -0x1000;
                        break;
                    case 6:
                        hi = -0x1000;
                        lo = 0x3000;
                        break;
                    }
                    ahead = m->m_10C - e->m_34;
                    c = ahead * 25 / 30 - e->m_A8;
                    lim2 = c < -e->m_A8 ? -e->m_A8 : c > 0x19000 ? 0x19000 : c;
                    if (ahead > 0 && d2.vz >= -lim2 && d2.vz <= e->m_9C && d2.vx <= e->m_94 + lo &&
                        d2.vx >= e->m_A0 - hi) {
                        m->m_490 = 8;
                    }
                }
                if (d2.vx <= e->m_94 && d2.vx >= e->m_A0 && d2.vz <= e->m_9C && d2.vz >= e->m_A8) {
                    dir.vx = em->m[0][2];
                    dir.vy = em->m[1][2];
                    dir.vz = em->m[2][2];
                    VecMul(&dir, e->m_34);
                    VecShr(&dir, 12);
                    func_800A6FA0(d1.vx, 0x1000, dist);
                    func_800A6FA0(d1.vy, 0x1000, dist);
                    func_800A6FA0(d1.vz, 0x1000, dist);
                    VecAdd(&dir, &d1);
                    if (!w->m_189) {
                        func_80062828(w, &pos, &dir, 0);
                    }
                }
            }
        }
    }
}

#define TAB49(t, i) (*(int *)((u8 *)&(t) + ((i) << 2)))

/* A kind's lowest and highest distance along the track, over its sections' points (the
 * sections' count read once: see its declaration; *lo's constant set before the first
 * section's read, which comes before the store) */
void func_80073AA0(void *g, int k, int *lo, int *hi) {
    int *ids;
    int s;
    int base;
    int i;
    int j;

    int m = 0x7FFFFFFF;
    ids = (int *)((u8 *)&D_800C849C + (k << 4));
    s = ids[0];
    *lo = m;
    j = TAB49(D_800C84EC, s);
    base = TAB49(D_800C860C, s * 11 + j);
    *hi = 0x80000000;
    if (*hi < base) {
        *hi = base;
    }
    if (base < *lo) {
        *lo = base;
    }
    for (i = 1; i < D_800C845C_49[k]; i++) {
        int nx, w;

        s = *++ids;
        j = TAB49(D_800C84EC, s);
        nx = *(int *)((u8 *)&D_800C8504 + ((j << 2) + (s * 11 << 2)));
        do {
            w = base + *(int *)((u8 *)&D_800C860C + ((j << 2) + (s * 11 << 2)));
            if (*hi < w) {
                *hi = w;
            }
            if (w < *lo) {
                *lo = w;
            }
            j = nx;
            nx = *(int *)((u8 *)&D_800C8504 + ((j << 2) + (s * 11 << 2)));
        } while (j != nx);
        w += 0x19000;
        if (*hi < w) {
            *hi = w;
        }
    }
}

// A distance along the track brought within half its length

// Whether the stretch from lo - m to hi + m is free of the pool's entries
// (but skip, those with skipv at 0x40 and, unless kind is -1, of other kinds)
// and, with racers, of the racers within 0x32000
// Each wrap written out on a variable set twice (a = lo - m; a -= e->m_38;), so loop.c leaves the
// sums in the loop; the length read again at each use, so it hoists those reads to a copy of the
// first (the original's len in $t2 and $t0) and the entries' count with them.
/* Whether the track from lo - m to hi + m is clear (distances wrapped around the lap's length) of
 * the pool's entries but skip, and with racers of every racer within 0x32000; 1 if so. */
int func_80073C2C(Pool49 *p, int lo, int hi, Track *t, int m, int racers, Ent49 *skip, int skipv,
                  int kind) {
    int half = t->m_lapLength >> 1;
    int i;

    for (i = 0; i < p->m_30; i++) {
        Ent49 *e = &p->m_34[i];

        if (e != skip && e->m_40 != skipv && (kind == -1 || e->m_04 == kind) && (e->m_80 & 1)) {
            int a = lo - m;
            int b;

            a -= e->m_38;
            if (half < a) {
                a -= t->m_lapLength;
            }
            if (a < -half) {
                a += t->m_lapLength;
            }
            b = hi + m;
            b -= e->m_38;
            if (half < b) {
                b -= t->m_lapLength;
            }
            if (b < -half) {
                b += t->m_lapLength;
            }

            if (a < 0 && b > 0) {
                return 0;
            }
        }
    }
    if (racers) {
        for (i = 0; i < p->m_0C; i++) {
            int pos = p->m_14[i]->m_30->m_208;
            int a = lo - pos - 0x32000;
            int b;

            if (half < a) {
                a -= t->m_lapLength;
            }
            if (a < -half) {
                a += t->m_lapLength;
            }
            b = hi - pos + 0x32000;
            if (half < b) {
                b -= t->m_lapLength;
            }
            if (b < -half) {
                b += t->m_lapLength;
            }

            if (b > 0 && a < 0) {
                return 0;
            }
        }
    }
    return 1;
}

// The point l is at on its section into v, and its direction (scaled by row k's byte) into d,
// added to v
static inline void Dir49(Track *t, Lnk49p *l, Vector3 *v, Vector3 *d, int k) {
    // The section as an int sum, the scaled index first: the original adds the table's base to
    // the index's register (&t->m_28[...] adds it the other way and moves five registers)
    TrackGateList *sec = (TrackGateList *)(l->m_40 * 20 + (int)t->m_lists);
    int j = l->m_44;
    {
        int x = sec->m_gates[j].m_pos.vx;
        int y = sec->m_gates[j].m_pos.vy;
        int z = sec->m_gates[j].m_pos.vz;

        v->vx = x;
        v->vy = y;
        v->vz = z;
    }
    d->vx = gSinCosTable[(sec->m_gates[j].m_heading - 0x400) & 0xFFF][1];
    d->vy = 0;
    d->vz = gSinCosTable[(sec->m_gates[j].m_heading - 0x400) & 0xFFF][0];
    VecMul(d, sec->m_lines[k][j].m_offset << 9);
    VecShr(d, 12);
    VecAdd(v, d);
}

void func_80073E54(Pool49 *p, Who49 *w, Track *t) {
    int best;
    Ent49 *e;

    if (p->m_2C && (e = func_800741D8(p, &best, w, t)) && !e->m_78 && !(e->m_80 & 4) &&
        func_80073C2C(p, e->m_38, e->m_38, t, 0x1E000, 0, e, -1, -1)) {
        Pos49 *m = w->m_30;
        Lnk49p *l = &m->m_1B4;
        int *pos = m->m_64;
        Vector3 v, d;
        Vector3 *pd;
        int len;
        int i;

        Dir49(t, l, &v, &d, e->m_04);
        pd = &d;
        VecSubToV(pd, &v, (Vector3 *)pos);
        len = VecLength(pd);
        for (i = 0; i < p->m_38; i++) {
            if (i == e->m_04) {
                continue;
            }
            Dir49(t, l, &v, &d, p->m_3C + i);
            {
                // Its own pointer, set once in the loop: hoisted into pd's $s0 while the
                // direction's &d stay sp + 0x38 (pd itself set here, set twice, stayed in the loop)
                Vector3 *q = &d;

                VecSubToV(q, &v, (Vector3 *)pos);
                if (VecLength(q) < len) {
                    break;
                }
            }
        }
        if (i == p->m_38 && best < p->m_4C) {
            e->m_80 |= 0xC;
        }
    }
}

/* The entry in use nearest ahead of w along the track, its distance in *best. */
Ent49 *func_800741D8(Pool49 *p, int *best, Who49 *w, Track *t) {
    int i;
    Ent49 *r = 0;
    int len;

    *best = 0x7FFFFFFF;
    len = t->m_lapLength;
    for (i = 0; i < p->m_30; i++) {
        Ent49 *e = &p->m_34[i];

        if (e->m_80 & 1) {
            int d = e->m_38;

            d -= w->m_30->m_208;

            if (d < 0) {
                d += len;
            }
            if (d < *best) {
                r = e;
                *best = d;
            }
        }
    }
    return r;
}

int func_80074270(Pool49 *g, Who49 *b, Track *c) {
    Pos49 *m = b->m_30;
    int ok = 0;
    int i, n, len, pos;
    s8 ids[24];
    int w[20];
    int d[20];

    if (b->m_189 || m->m_10C <= 0x1DFFF) {
        ok = 1;
    }
    if (!ok) {
        return 0;
    }
    len = c->m_lapLength;
    pos = m->m_208;
    n = 0;
    {
        Ent49 *e = g->m_34;

        for (i = 0; i < g->m_30; i++, e++) {
            if (!(e->m_80 & 1)) {
                continue;
            }
            {
                int k = func_800A6FA0(e->m_34, e->m_34, 0x1E000) << 1;
                int t = pos - e->m_38;

                if (t < 0) {
                    t += len;
                }
                if (t < k + 0xFA000) {
                    ids[n] = i;
                    w[n] = k;
                    d[n] = t;
                    n++;
                }
            }
        }
    }
    {
        int a;

        for (a = 0; a < n - 1; a++) {
            for (i = a + 1; i < n; i++) {
                if (d[a] > d[i]) {
                    int t = d[i];
                    s8 y = ids[i];
                    int z = w[i];

                    ids[i] = ids[a];
                    w[i] = w[a];
                    d[i] = d[a];
                    ids[a] = y;
                    w[a] = z;
                    d[a] = t;
                }
            }
        }
    }
    {
        int k = 0x7000;

        for (i = 0; i < n; k += 0xA000, i++) {
            if (w[i] >= d[i] - k) {
                func_80072D80_49(&g->m_34[ids[i]], 0);
            }
        }
    }
    return n >= 4;
}

/* The AI's tables, this file's .data (0x800C8454): defined under second names, as the
 * functions read them through the one-int declarations above */
int D_800C8454 = 0;
int D_800C8458 = 0;
int D_800C845C_tab[5] __asm__("D_800C845C") = {1, 1, 1, 2, 2};
int D_800C8470_tab[5] __asm__("D_800C8470") = {1, 2, 2, 2, 2};
int D_800C8484_tab[6] __asm__("D_800C8484") = {0, 1, 0, 0, 0, 1};
int D_800C849C_tab[20] __asm__("D_800C849C") = {
    0x0,    0xFFFF, 0xFFFF, 0xFFFF, 0x1,    0xFFFF, 0xFFFF, 0xFFFF, 0x2,    0xFFFF,
    0xFFFF, 0xFFFF, 0x0,    0x3,    0xFFFF, 0xFFFF, 0x0,    0x4,    0xFFFF, 0xFFFF};
int D_800C84EC_tab[6] __asm__("D_800C84EC") = {0, 1, 1, 1, 8, 1};
int D_800C8504_tab[66] __asm__("D_800C8504") = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 6,
                                                0, 0, 0, 0, 0, 0, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                                2, 3, 4, 5, 6, 0, 0, 0, 0, 0, 0, 8, 3, 4, 5, 6, 0,
                                                0, 2, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int D_800C860C_tab[66] __asm__("D_800C860C") = {
    0x0,     0x0,      0x0,      0x0,     0x0,     0x0,     0x0,     0x0, 0x0,      0x0,     0x0,
    0x96000, 0x0,      0x0,      0x0,     0x0,     0x32000, 0x64000, 0x0, 0x0,      0x0,     0x0,
    0x96000, 0x0,      0x32000,  0x64000, 0x0,     0x0,     0x0,     0x0, 0x0,      0x0,     0x0,
    0x2D000, -0x37000, -0x2D000, -0xF000, -0x5000, 0x5000,  0x23000, 0x0, 0x0,      0x0,     0x0,
    0x2D000, -0x4B000, -0x28000, -0xF000, -0x5000, 0x5000,  0x23000, 0x0, -0x2D000, 0x0,     0x0,
    0x64000, 0x0,      0x0,      0x0,     0x0,     0x0,     0x0,     0x0, 0x0,      0x32000, 0x0};
int D_800C8714_tab[6] __asm__("D_800C8714") = {0x0, 0x28000, 0x1E000, 0x28000, 0x28000, 0x28000};
int D_800C872C_tab[4] __asm__("D_800C872C") = {0x1E000, 0x28000, 0x0, 0x0};

/* This file's .sbss (0x800CB850; docs/data_map.md, ".bss"): two normals of
 * 16 bytes (a Vector3 and a word), each on 8, under names of their own (the
 * code reads them through its int declarations above). */
extern "C" {
int D_800CB850_def[4] __asm__("D_800CB850");
int D_800CB860_def[4] __asm__("D_800CB860");
}
