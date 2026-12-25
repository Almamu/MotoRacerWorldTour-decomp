#include "common.h"
#include "psyq.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-49-langimg-chunk48.md). */

extern "C" {
// A track's section, 0x68 bytes: its points
struct Ent48 {
    s8 m_00;
    s8 m_01;
    s8 m_02; // -1: the end of the track
    u8 m_03;
    int m_04;
    int m_08; // how many points
    void *m_0C;
    u8 m_10[0x40];
    struct Ent48 *m_50; // the next section
    struct Ent48 *m_54; // the previous one
    struct Link48 {
        struct Link48 *m_00; // the next
        short *m_04;         // a section's id
    } m_58, m_60;            // the sections ahead, behind
};
// A list: its entries
struct List48 {
    Ent48 *m_00;
};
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
struct Vec48 {
    long vx, vy, vz;
};
// A vector with its padding, 16 bytes
struct Vec4_48 {
    long vx, vy, vz, pad;
};
struct Obj48 {
    int m_00;
    int m_04;
    Vec48 m_08;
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
    Vec48 m_B4;
    u8 m_C0[0xC];
};
// A track: its length at 0x2C
struct Trk48 {
    u8 m_00[0x2C];
    int m_2C;
};
// A bike, 0x568 bytes (chunk_38's Bike38)
struct Def48;
struct Bike48 {
    union {
        u32 m_00; // flags: bit 6, in the race
        u8 m_00b[4];
    };
    u8 m_04[0x2C];
    struct Def48 *m_30;
    u8 m_34[0x534];
};
// The run (chunk_38's Run38)
struct Run48 {
    u8 m_00[0x2E8];
    Bike48 m_2E8[5];
    u8 m_1DF0[0x18];
    int m_1E08; // the race's state
};
struct Game48 {
    u8 m_00[0x378];
    Run48 *m_378;
};
extern Game48 *gRace;
extern int D_800D6100; // the frame's time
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
    Bike48 *m_14[5];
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

extern int D_800D60FC;
// The time read as a struct's field: func_80072A3C's load then may alias the object's stores and
// stays above them, as the original's (read as a plain int, GCC schedules it after them).
struct Time48 {
    int m_00;
};
extern Time48 D_800D60FC_s __asm__("D_800D60FC");
extern int D_800C872C; // tables, declared small (chunk_37's case)
extern int D_800C84EC;
extern int D_800C860C;
extern int D_800C845C;
extern int D_800C8470;
extern int D_800C849C;
extern int D_800C8714;
extern int D_800C8484;
extern int D_800C8504; // each point's next, 11 per kind
void func_8001C4A0(Trk48 *t, int a, int b, Vec48 *v, MATRIX *m, int *z, Obj48 *o, int id);
void *func_80070D98(Ent48 *e, int i);
int func_80070CCC(void *a, Vec48 *p);

void *memset(void *d, int c, unsigned int n);
int abs(int x);

Ent48 *func_8007142C(List48 *l, int i);
int func_80070DB0(Ent48 *e);
int func_80070DD0(Ent48 *e);
int func_80071464(List48 *l, short *sec, short *pt, int a, int *dist, s8 step, int x, int f,
                  int end);
int func_80070E40(Ent48 *e, int pt, int a, int *dist, int step, int f, int end, int hi, int lo);
int func_800716A0(List48 *l, short *sec, short *pt, int a, int *dist, int dir, int x);
void func_80071E1C(Obj48 *o);
void func_800728E0(Obj48 *o, Src48 *q, int unused, int k, Def48 *t, int a, int n, Obj48 **prev,
                   int id, int b, int c);
void func_80072A3C(Obj48 *o, int k, int a, int n, Obj48 **prev, Src48 *q, int c);
int func_8007351C(Group48 *g, int k);
void func_80073AA0(Group48 *g, int k, int *x, int *y);
int func_80073C2C(Group48 *g, int x, int y, int c, int a, int b, int d, int e, int f);
Obj48 *func_8007345C(Group48 *g, Group48 *h);
int func_800731EC(Group48 *g, int k, Def48 *t, int c, int side);
int func_80071994(void *o, int deep, Ent48 **pe, int *pi, Vec48 *x, int *pr, int *pflag);
void func_80072D00(Obj48 *o);
void func_80071ED8(Obj48 *o, Group48 *g, int c);
int func_80074270(Group48 *g, Bike48 *b, int c);
void func_80072ED4(Group48 *g, int c);
void func_80072D80(Obj48 *o);
void func_80072DA0(Group48 *g, Run48 *r);
}

Ent48 *func_8007142C(List48 *l, int i) {
    Ent48 *p = l->m_00;
    Ent48 *r = 0;

    if (p && i != -1) {
        r = &p[i];
    }
    return r;
}

/* A walk of step points from point *pt of section *sec, through func_80070E40, into the next
 * or previous sections when it runs off one end (func_800716A0); *sec and *pt updated. 0 (and
 * *dist the largest) when it ends nowhere. */
int func_80071464(List48 *l, short *sec, short *pt, int a, int *dist, s8 step, int x, int f,
                  int end) {
    int r = 0;
    int lo = -1;
    int hi = -1;

    if (x != -1) {
        lo = x & 0xFFFF;
        hi = (u32)x >> 16;
    }
    if (*pt != -1) {
        Ent48 *e = func_8007142C(l, *sec);
        int k = *pt;

        if (e) {
            k = func_80070E40(e, k, a, dist, step, f, end, hi, lo);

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
                        short *n = e->m_58.m_04;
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

#ifdef NON_MATCHING
// The candidates' first walker shares its address with the init loop's array base (the inline's
// parameter) where the original computes it again, so the walkers' registers differ; the
// original also loads x and a -1 before the init loop that nothing uses (24 aligned, the stack
// slots, the calls and the length are the original's).
int func_800716A0(List48 *l, short *sec, short *pt, int a, int *dist, int dir, int x) {
    int r = 1;
    int ends = 0;
    Cand48 c[16];
    short cs, cp;
    Ent48 *e = func_8007142C(l, *sec);
    Ent48::Link48 *k;
    int i, best, min;
    int *pd, *ps, *pp;
    int end;
    int step; // an int, narrowed at the call (the original's sll/sra of the -1 or 1)

    Clear48(c);
    switch (dir) {
    case 0:
        k = &e->m_60;
        break;
    case 1:
        k = &e->m_58;
        break;
    }
    pp = &c[0].pt;
    ps = &c[0].sec;
    pd = &c[0].dist;
    for (; k; k = k->m_00) {
        if (k->m_04) {
            Ent48 *n;

            cs = *k->m_04;
            n = func_8007142C(l, cs);
            switch (dir) {
            case 0:
                end = func_80070DB0(e);
                step = -1;
                cp = n->m_08 - 1;
                break;
            case 1:
                end = func_80070DD0(e);
                cp = 0;
                step = 1;
                break;
            }
            if (func_80071464(l, &cs, &cp, a, pd, step, x, 1, end)) {
                *ps = cs;
                *pp = cp;
                ends = func_8007142C(l, cs)->m_02 != -1;
            }
            pp += 3;
            ps += 3;
            pd += 3;
        }
    }
    best = -1;
    min = 0x7FFFFFFF;
    for (i = 0; i < 16; i++) {
        if (c[i].dist >= 0 && c[i].sec != -1 && c[i].dist < min) {
            if (!ends || func_8007142C(l, c[i].sec)->m_02 != -1) {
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
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_48", func_800716A0);
#endif

int func_80071994(void *o, int deep, Ent48 **pe, int *pi, Vec48 *x, int *pr, int *pflag) {
    int found = 0;
    int last = 0;
    Ent48 *e = *pe;
    int t;

    do {
        int r = func_80070CCC(func_80070D98(e, *pi), x);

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
                Ent48 *p = e->m_54;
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
            *pr = func_80070CCC(func_80070D98(e, *pi), x);
        } else if (deep) {
            Ent48 *p = e->m_50;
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

// A plane: its normal and its distance (chunk_66's Plane66)
struct Plane48 {
    Vec48 *m_n;
    int m_d;
};
extern "C" {
void func_80070C10(void *a, Vec48 *f, Vec48 *b);
Vec48 *func_800998D0(Vec48 *d, Vec48 *a, Vec48 *b); // a - b
void func_80098E9C(Vec48 *v);                       // normalized
Vec48 *func_80099CB0(Vec48 *d, Vec48 *a, Vec48 *b); // a x b
void func_80099DA0(Vec48 *d, Vec48 *s, int k); // s << k (as void: the copy after it in $v0, $v1)
Plane48 *func_80096E7C(Plane48 *p);
void func_80096E8C(Plane48 *p, Vec48 *n, Vec48 *v);
int func_80096F8C(Plane48 *p, Vec48 *v);
// Two local statics' guards and the statics, the planes' normals (their constructors empty,
// so only the guards are set). The normals are declared small, so their addresses are one la
// each (with split addresses the second guard's delay slot takes the lui)
extern int D_800C8454, D_800C8458;
extern int D_800CB850, D_800CB860;
int func_80071BCC(Vec48 p, void *a, void *b);
}

static inline Vec48 *SetVec48(Vec48 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
    return v;
}

static inline void CopyVec48(Vec48 *d, Vec48 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Whether p lies between two sections a and b: in front of a's start and behind b's, and
 * inside the planes through their front and back points, upright along the sections. */
int func_80071BCC(Vec48 p, void *a, void *b) {
    Vec48 f1, b1, f2, b2;
    Vec48 d1, d2, n1, n2;
    int r = 0;

    if (func_80070CCC(a, &p) >= 0 && func_80070CCC(b, &p) < 0) {
        func_80070C10(a, &f1, &b1);
        func_80070C10(b, &f2, &b2);
        {
            Vec48 t;
            Vec48 c;
            Vec48 u;
            Vec48 u2;

            func_800998D0(&t, &f2, &f1);
            CopyVec48(&d1, &t);
            func_800998D0(&t, &b2, &b1);
            CopyVec48(&d2, &t);
            func_80098E9C(&d1);
            func_80098E9C(&d2);
            func_80099CB0(&c, &d1, SetVec48(&u, 0, 0x1000, 0));
            func_80099DA0(&t, &c, 2);
            CopyVec48(&n1, &t);
            func_80099CB0(&c, &d2, SetVec48(&u2, 0, 0x1000, 0));
            func_80099DA0(&t, &c, 2);
            CopyVec48(&n2, &t);
        }
        {
            Plane48 p1;
            Plane48 p2;

            func_80096E7C(&p1);
            func_80096E7C(&p2);
            if (!D_800C8454) {
                D_800C8454 = 1;
            }
            if (!D_800C8458) {
                D_800C8458 = 1;
            }
            p1.m_n = (Vec48 *)&D_800CB850;
            func_80096E8C(&p1, &n1, &f1);
            if (func_80096F8C(&p1, &p) <= 0) {
                p2.m_n = (Vec48 *)&D_800CB860;
                func_80096E8C(&p2, &n2, &b1);
                r = func_80096F8C(&p2, &p) >= 0;
            }
        }
    }
    return r;
}

static inline void ZeroVec48(Vec48 *v) {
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

static inline void VecCopyL48(Vec48 *d, Vec48 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

extern "C" {
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
int func_8001B350(Pt48 **p, Vec48 *v);
MATRIX *func_80098674(MATRIX *a, MATRIX *b, MATRIX *out);
Vec48 *func_8009887C(long *in, long *out);
Vec48 *func_8009964C(Vec48 *v, int k);
Vec48 *func_800997D0(Vec48 *v, Vec48 *a);
Vec48 *func_80099834(Vec48 *v, Vec48 *a);
Vec48 *func_80099908(Vec48 *d, Vec48 *a, Vec48 *b);
Vec48 *func_80099D48(Vec48 *v, int k);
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
    r->m[0][2] = sn;
    r->m[2][0] = -sn;
    r->m[2][2] = cs;
    r->m[0][0] = cs;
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
    func_80098674(o, r, m);
    func_8009887C(r->t, m->t);
    func_800997D0((Vec48 *)m->t, (Vec48 *)o->t);
    *o = *m;
}

static inline void SetT48(MATRIX *m, Vec48 *v) {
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
#ifdef NON_MATCHING
// Registers only, in the rotations (29 off, 26 aligned): the original keeps m.t in a saved
// register and computes r.t at each use, ours the other way round, and the saved registers
// follow. &r through a local passed to both products (&m computed at each call, as the
// original) took it from 77; the next point read in a variable of its own, from 90.
void func_80071ED8(Obj48 *o, Group48 *g, int c) {
    Trk48 *tr = (Trk48 *)c;

    if (!(o->m_80 & 1)) {
        return;
    }
    {
        int now = D_800D60FC;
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

                o->m_48 = D_800D60FC;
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
            int half = tr->m_2C >> 1;
            int dd = o->m_38 - g->m_14[i]->m_30->m_208;

            while (half < dd) {
                dd -= tr->m_2C;
            }
            while (dd < -half) {
                dd += tr->m_2C;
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
            pos += tr->m_2C;
        }
        if (tr->m_2C < pos) {
            pos -= tr->m_2C;
        }
        z = 0;
        func_8001C4A0(tr, o->m_38, pos, (Vec48 *)&p, (MATRIX *)&d, &z, o, o->m_04);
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
        func_8001B350(&o->m_AC, (Vec48 *)&p);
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
            func_8001C4A0(tr, o->m_38, pos, (Vec48 *)&q, (MATRIX *)&s, &z, o, o->m_04 + 1);
            func_80099834((Vec48 *)&q, (Vec48 *)&p);
            func_8009964C((Vec48 *)&q, o->m_3C);
            func_80099D48((Vec48 *)&q, 12);
            func_800997D0((Vec48 *)&p, (Vec48 *)&q);
        }
        o->m_14.m[0][2] = d.vx;
        o->m_14.m[1][2] = d.vy;
        o->m_14.m[2][2] = d.vz;
        q.vx = d.vz;
        q.vy = 0;
        q.vz = -d.vx;
        func_80098E9C((Vec48 *)&q);
        o->m_14.m[0][0] = q.vx;
        o->m_14.m[1][0] = q.vy;
        o->m_14.m[2][0] = q.vz;
        func_80099908((Vec48 *)&x, (Vec48 *)&d, (Vec48 *)&q);
        func_80098E9C((Vec48 *)&x);
        o->m_14.m[0][1] = x.vx;
        o->m_14.m[1][1] = x.vy;
        o->m_14.m[2][1] = x.vz;
        SetT48(&o->m_14, (Vec48 *)&p);
        VecCopyL48(&o->m_08, (Vec48 *)&p);
        {
            Flag48 *f = o->m_84;
            Vec48 *v = &o->m_08;

            f->m_34->t[0] = v->vx;
            f->m_34->t[1] = v->vy;
            f->m_34->t[2] = v->vz;
        }
        if (b) {
            int cs = gSinCosTable[b & 0xFFF][1];
            int sn = gSinCosTable[b & 0xFFF][0];
            MATRIX *pr = &r;

            RotY48(&r, sn, cs);
            MulRot48(&o->m_14, pr, &m);
            sn = gSinCosTable[a & 0xFFF][0];
            cs = gSinCosTable[a & 0xFFF][1];
            RotZ48(&r, sn, cs);
            MulRot48(&o->m_14, pr, &m);
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_48", func_80071ED8);
#endif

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
    int now = D_800D60FC_s.m_00;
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
        Trk48 *tr = (Trk48 *)c;
        Group48 *g = (Group48 *)q;
        int pos = o->m_38;
        int z = 0;
        Vec48 v;
        MATRIX m;
        int col;

        if (pos < 0) {
            pos += tr->m_2C;
        }
        if (tr->m_2C < pos) {
            pos -= tr->m_2C;
        }
        func_8001C4A0(tr, pos, pos, &v, &m, &z, o, o->m_04);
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
    o->m_48 = D_800D60FC;
}

static inline Bike48 *func_80072DA0_bike(Run48 *r, int k) {
    Bike48 *b = 0;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    return b;
}

void func_80072DA0(Group48 *g, Run48 *r) {
    if (g->m_2C) {
        int n, i, k;
        Bike48 *b, *first;

        g->m_04 = 0x12345678;
        n = 0;
        g->m_00 = 0;
        g->m_08 = 1;
        first = r->m_2E8;
        g->m_10 = 6;
        b = &r->m_2E8[4];
        do {
            if ((b->m_00 >> 6) & 1) {
                n++;
            }
        } while (b-- != first);
        i = 0;
        k = 0;
        g->m_0C = n;
        g->m_28 = 1;
        if (n) {
            Bike48 **p = g->m_14;

            do {
                b = func_80072DA0_bike(r, k++);
                if ((b->m_00 >> 6) & 1) {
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
    if (g->m_2C && gRace->m_378->m_1E08 != 2) {
        int i, k, keep;
        Def48 *d;

        g->m_00 = (D_800D6100 << 12) / 1000;
        for (i = 0; i < g->m_30; i++) {
            g->m_34[i].m_80 |= 2;
        }
        g->m_04 = g->m_04 * 214013 + 2531011;
        k = ((g->m_04 >> 16) & 0x7FFF) % g->m_0C;
        d = g->m_14[k]->m_30;
        keep = 0;
        if (d->m_10C <= D_800C872C || (g->m_14[k]->m_00b[0] >> 7)) {
            keep = 1;
        }
        for (i = 0; i < g->m_0C; i++) {
            if (func_80074270(g, g->m_14[i], c) && k == i) {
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
        int ok = func_8007351C(g, k);
        int n = *(int *)((u8 *)&D_800C845C + (k << 2));

        if (ok >= 2) {
            int seed = t->m_10C;
            int x, y, base;

            if (side) {
                g->m_50 = g->m_48 + 0x3C000;
            } else {
                g->m_50 = g->m_44 - 0x3C000;
            }
            func_80073AA0(g, k, &x, &y);
            base = t->m_208 + g->m_50;
            y += base;
            x += base;
            if (func_80073C2C(g, x, y, c, g->m_40, 1, 0, -1, -1)) {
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
                    Obj48 *o = func_8007345C(g, g);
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
