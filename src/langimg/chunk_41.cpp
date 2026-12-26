#include "common.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/race.h"
#include "langimg/mr3.h"

void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");

void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)

/* An object on chunk_40's class (docs/matching/issue-42-langimg-chunk41.md) */

extern "C" {
struct Kind41 {
    u8 m_00[4];
    s8 m_04;
};
struct SVec41 {
    short x;
    short y;
    short z;
    short pad;
};
// A state: its kind, a value, two vectors
struct St41 {
    Kind41 *m_00;
    int m_04;
    Vector3 m_08;
    Vector3 m_14;
};
struct Obj41 {
    u8 m_00[0x50];
    void *m_50;      // the vtable
    RaceEntry *m_54; // its entry
    u8 m_58;
    s8 m_59;
    u8 m_5A;
    u8 m_5B[6];
    u8 m_61;
    u8 m_62[2];
    int m_64[3];
    short m_70[3]; // the angles
    u8 m_76[2];
    Vector3 m_78;
    u8 m_84[0x48];
    int m_CC;
    int m_D0; // an angle, in 2pi * 4096ths
    u8 m_D4[0x38];
    int m_10C;
    u8 m_110[8];
    int m_118; // the top speed
    u8 m_11C[0x18];
    int m_134;
    u8 m_138[0x15];
    s8 m_14D;
    u8 m_14E[0xA];
    u8 m_158;
    u8 m_159[3];
    u32 m_15C; // up to 16
    int m_160; // two bits shifted in each time
    Vector3 m_164;
    int m_170;
    Vector3 m_174;
    Vector3 m_180;
    Vector3 m_18C;
    int m_198;
    Vector3 m_19C;
    Vector3 m_1A8;
    RaceEntry *m_1B4; // the next entry on the track
    RaceEntry *m_1B8; // the one before
    u8 m_1BC[0x38];
    int m_1F4; // the section
    int m_1F8; // and the point
    int m_1FC; // the next section
    int m_200; // and point
    u8 m_204[0xC];
    int m_210; // the lane
    u8 m_214[0xC];
    St41 *m_220;
    St41 *m_224;
    St41 *m_228;
    St41 *m_22C;
    St41 *m_230;
    u8 m_234[0x38];
    Vector3 m_26C;
    int m_278;
    Vector3 m_27C;
    u8 m_288[0x4];
    int m_28C;
    u8 m_290[0x4];
    int m_294;
    int m_298; // the angles, as ints
    int m_29C;
    int m_2A0;
    struct MATRIX m_2A4;
    struct MATRIX m_2C4;
    Vector3 m_2E4;
    Vector3 m_2F0;
    Vector3 m_2FC;
    int m_308;
    Vector3 m_30C;
    Vector3 m_318;
    int m_324;
    Vector3 m_328;
    int m_334;
    int m_338, m_33C, m_340, m_344, m_348, m_34C, m_350, m_354, m_358;
    short m_35C;
    short m_35E;
    u8 m_360[0xC];
    int m_36C, m_370, m_374;
    u8 m_378[0x4];
    int m_37C, m_380, m_384;
    u8 m_388[0x68];
    int m_3F0;
    int m_3F4, m_3F8, m_3FC, m_400;
    Vector3 m_404;
    int m_410;
    u8 m_414[0xC];
    int m_420, m_424, m_428, m_42C;
    u8 m_430[0x4];
    int m_434, m_438, m_43C, m_440, m_444, m_448, m_44C;
    int m_450; // its index
    int m_454, m_458;
    int m_45C, m_460, m_464, m_468;
    int m_46C, m_470, m_474, m_478;
    int m_47C, m_480, m_484, m_488;
    int m_48C;
    int m_490;
    int m_494;
    int m_498;
};
extern int D_800C7684; // a vtable
void func_80062EEC(Obj41 *o, int f);
int func_80063428(Obj41 *o);
void func_80063434(Obj41 *o, int v);
int func_8006343C(Obj41 *o);
void func_80063448(Obj41 *o, int v);
int func_80063450(Obj41 *o);
void func_8006347C(Obj41 *o, Vector3 v);
int func_80063A04(Obj41 *o);
int func_80063A30(Obj41 *o);
int func_80063A5C(Obj41 *o);
void func_800643BC(Obj41 *o, int f);
void func_80063848(Obj41 *d, Obj41 *s);
// chunk_44's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_44(MATRIX *m, SVec41 *a);
void func_800643E4(Obj41 *o);
struct Mode41 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
// An entry's bike and its mode, as chunk_41 reads them (race.h's RaceEntry::m_bike is the
// bike's base, RaceEntryX, and m_2C is untyped)
#define BIKE41(e) ((Obj41 *)(e)->m_bike)
#define MODE41(e) ((Mode41 *)(e)->m_2C)
// A motor's values (0x34 bytes)
struct Mot41 {
    int m_00, m_04, m_08, m_0C, m_10, m_14, m_18, m_1C, m_20, m_24, m_28, m_2C, m_30;
};
void func_80063C60(Obj41 *o, int *p, u8 *q, int a, int k, Obj41 *other, int d);
void func_80063A68(Obj41 *o, CModuleMr3 *g);
extern int D_800CB44C;
extern int D_800CB428, D_800CB430, D_800CB434, D_800CB438, D_800CB43C, D_800CB440, D_800CB444;
extern int D_800CB450, D_800CB454, D_800CB458, D_800CB45C, D_800CB460, D_800CB464, D_800CB468;
extern int D_800CB46C, D_800CB470, D_800CB474;
extern int D_800D5F30;
extern int D_800D5F4C;
void func_80064AA0(Obj41 *o, CModuleMr3 *g, RaceEntry *b, int k);
Obj41 *func_80062E40(Obj41 *o); // the base's constructor, returning this
void func_800643E4(Obj41 *o);
void func_8006348C(Obj41 *o, int *a, int *b);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_41(void *o, short *v);
// The grid's cells (56 bytes each), found by position
struct Cel41 {
    u8 m_00[0x38];
};
struct Grid41 {
    u8 m_00[4];
    Cel41 *m_04;
};
int CollSurfaceFindFace(Grid41 *g, Vector3 *v, int a, int exact);
void func_800634BC(Obj41 *o, Grid41 *g);
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
extern int D_800CB448;
void func_800650F8(Obj41 *o, int *out, Track *t);
void func_800642D0(Obj41 *o);
Obj41 *func_80064340(Obj41 *o);
int func_80065044(Obj41 *o, int i, int j, int k, int s, int max, Track *t);
}

int func_80063428(Obj41 *o) {
    return o->m_CC;
}

void func_80063434(Obj41 *o, int v) {
    o->m_CC = v;
}

int func_8006343C(Obj41 *o) {
    return o->m_D0;
}

void func_80063448(Obj41 *o, int v) {
    o->m_D0 = v;
}

/* The angle in 4096ths of a turn. */
int func_80063450(Obj41 *o) {
    return (o->m_D0 << 12) / 25736;
}

// An empty method in two vtables: its vector, passed by value in $a1-$a3,
// goes to its stack home (the stores are ordinary insns, so one fills the
// jr delay slot). A varargs function saves $a0 too.
void func_8006347C(Obj41 *o, Vector3 v) {
}

void func_8006348C(Obj41 *o, int *a, int *b) {
    if (a) {
        *a = o->m_1F4;
    }
    if (b) {
        *b = o->m_1F8;
    }
}

// A vector copied with all three loads first (chunk_47's VecCopyL)
static inline void VecCopyL41(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// A turn about y alone, from r's heading made unit length (stored by columns)
static inline void Yaw41(MATRIX *m, MATRIX *r) {
    int a = r->m[0][2];
    int b = r->m[2][2];
    int l = MathSqrt(a * a + b * b);

    if (l) {
        l = 0x1000000 / l;
    }
    a = a * l >> 12;
    b = b * l >> 12;
    m->m[0][0] = b;
    m->m[1][0] = 0;
    m->m[2][0] = -a;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->m[2][1] = 0;
    m->m[0][2] = a;
    m->m[1][2] = 0;
    m->m[2][2] = b;
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
}

static inline void SetV41(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The cell at p, or none
static inline Kind41 *Cell41At(Grid41 *g, Vector3 *p) {
    Kind41 *c = 0;
    int k = CollSurfaceFindFace(g, p, 0, 0);

    if (k != -1) {
        c = (Kind41 *)&g->m_04[k];
    }
    return c;
}

// A state given a new cell (the old one kept) and position
static inline void Push41(St41 *s, Kind41 *c, Vector3 *p) {
    Kind41 *old = s->m_00;

    s->m_00 = c;
    s->m_04 = (int)old;
    VecCopyL41(&s->m_08, p);
}

// A vector turned by m, and moved: one call each, so their address arguments are rebuilt
// at each call (func_800634BC)
static inline void Mul41(MATRIX *m, Vector3 *w, Vector3 *v) {
    VecRotate(m, w, v);
}
static inline void Add41(Vector3 *v, Vector3 *t) {
    VecAdd(v, t);
}
/* The cells under the object and at 0x147A to either side, pushed into its states. The two
 * turns' calls are one-call inlines, so &v is built for each (its register born only at
 * VecAddTo), with &m.t taken between the first two calls and &out before the turn. */
void func_800634BC(Obj41 *o, Grid41 *g) {
    Vector3 p;
    MATRIX m;
    MATRIX r;
    Vector3 out;
    Vector3 v;
    Vector3 w;
    Vector3 w2;
    Kind41 *c;
    Vector3 *pos;
    Vector3 *mt;
    Vector3 *po;

    o->m_61 = 0;
    p = *(Vector3 *)o->m_64;
    pos = (Vector3 *)o->m_64;
    c = Cell41At(g, &p);
    Push41(o->m_220, c, &p);
    MatRotationSV_41(&r, o->m_70);
    r.t[2] = 0;
    r.t[1] = 0;
    r.t[0] = 0;
    Yaw41(&m, &r);
    po = &out;
    SetV41(&w, 0, 0, 0x147A);
    Mul41(&m, &w, &v);
    mt = (Vector3 *)m.t;
    Add41(&v, mt);
    VecAddToV(po, pos, &v);
    VecCopyL41(&p, &out);
    c = Cell41At(g, &p);
    Push41(o->m_224, c, &p);
    Push41(o->m_22C, c, &p);
    SetV41(&w2, 0, 0, 0x147A);
    Mul41(&m, &w2, &v);
    Add41(&v, mt);
    VecSubTo(&out, pos, &v);
    VecCopyL41(&p, &out);
    c = Cell41At(g, &p);
    Push41(o->m_228, c, &p);
    Push41(o->m_230, c, &p);
}

static inline void StCopy41(St41 *d, St41 *s) {
    d->m_00 = s->m_00;
    d->m_04 = s->m_04;
    VecCopyL41(&d->m_08, &s->m_08);
    VecCopyL41(&d->m_14, &s->m_14);
}

/* The states copied from s. */
void func_80063848(Obj41 *d, Obj41 *s) {
    StCopy41(d->m_220, s->m_220);
    StCopy41(d->m_224, s->m_224);
    StCopy41(d->m_228, s->m_228);
    StCopy41(d->m_230, s->m_230);
    StCopy41(d->m_22C, s->m_22C);
}

int func_80063A04(Obj41 *o) {
    int r = 0;

    if (o->m_22C && o->m_22C->m_00) {
        r = o->m_22C->m_00->m_04;
    }
    return r;
}

int func_80063A30(Obj41 *o) {
    int r = 0;

    if (o->m_230 && o->m_230->m_00) {
        r = o->m_230->m_00->m_04;
    }
    return r;
}

int func_80063A5C(Obj41 *o) {
    return o->m_134;
}

/* Each bike of mode 2 in turn: the others within range ahead and behind passed to func_80063C60. */
void func_80063A68(Obj41 *o, CModuleMr3 *g) {
    RaceEntry *self = o->m_54;
    int k;

    switch (g->m_race->m_10->m_state) {
    case 1:
    case 4:
        k = 0x3000;
        break;
    case 2:
    case 5:
    case 6:
        k = 0x4000;
        break;
    case 3:
    case 7:
    case 8:
        k = 0x2000;
        break;
    }
    do {
        if (!o->m_14D) {
            Track *t;
            RaceEntry **at;

            // Four loop levels weigh t's set (refs 16 -> 20 over its
            // life), so t outranks o for the saved registers as in the
            // original ($s1 for t, $s2 for o).
            do {
                do {
                    do {
                        do {
                            t = g->m_3EC;
                        } while (0);
                    } while (0);
                } while (0);
            } while (0);
            // TrackGap's first argument pinned to $a0 and set before the second test and at
            // the end of the first loop's body, not in the loop's test: reorg fills the
            // second test's delay slot with the first copy (backward scan), the jump into
            // the loop with at (set after b), and the body's last branch with the second
            // copy, as the original. As a plain argument the copy starts the test and the
            // jump takes it from there (at then lands in the first test's slot).
            register Track *ta asm("$4");

            if (t->m_enabled && (ta = t, o->m_1B4)) {
                RaceEntry *b = o->m_1B8;
                Obj41 *p;
                int d;

                at = &o->m_1B4;
                while (p = BIKE41(b), d = TrackGap(ta, (RacePos *)at, (RacePos *)&p->m_1B4),
                       d <= t->m_38) {
                    if (d < -0x1FFF) {
                        break;
                    }
                    {
                        int *pos = p->m_64;
                        u8 *vel = p->m_11C;
                        int sp = p->m_10C;

                        func_80063C60(o, pos, vel, sp, k, p, d);
                    }
                    b = p->m_1B8;
                    if (b == o->m_54) {
                        break;
                    }
                    ta = t; // $a0 again for the next TrackGap (the call above took it)
                }
                b = o->m_1B4;
                while (p = BIKE41(b), d = TrackGap(t, (RacePos *)at, (RacePos *)&p->m_1B4),
                       d <= t->m_38) {
                    if (d <= 0) {
                        break;
                    }
                    {
                        int *pos = p->m_64;
                        u8 *vel = p->m_11C;
                        int sp = p->m_10C;

                        func_80063C60(o, pos, vel, sp, k, p, d);
                    }
                    b = p->m_1B4;
                    if (b == o->m_54) {
                        break;
                    }
                }
            }
        }
        o = BIKE41(o->m_1B4);
    } while (((o->m_54->m_flags << 26) >> 27) == 2 && self != o->m_54);
}

extern "C" {
Vector3 *VecPerpY(Vector3 *out, Vector3 *in);
}

// A vector copied field by field
static inline void VecCopy41(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

/* Another bike close by (at pos, heading dir, at speed a, d along the track): this one's push
 * away from it and its speed limit behind it. */
void func_80063C60(Obj41 *o, int *pos_p, u8 *dir_p, int a, int k, Obj41 *other, int d) {
    Vector3 dn, w, u, d2, v, r, t, e, n, side, f, h, x, g;
    Vector3 *pos = (Vector3 *)pos_p;
    Vector3 *dir = (Vector3 *)dir_p;
    int dot, sa, sp, len, s1, flag, lim, hi, lo;
    Vector3 *dst;
    Vector3 *pw;
    Vector3 *pu;

    if (BIKE41(o->m_54)->m_59) {
        return;
    }
    dn = *dir;
    sa = a;
    sp = o->m_10C;
    VecNormalize(&dn);
    w = *(Vector3 *)o->m_64;
    pu = &u;
    VecMulTo(&d2, &dn, 2);
    VecAddToV(&u, pos, &d2);
    VecSub(&w, &u);
    w.vy = 0;
    if (d < 0) {
        w.vx = -w.vx;
        w.vz = -w.vz;
    }
    u = *(Vector3 *)o->m_11C;
    u.vy = 0;
    v = *dir;
    v.vy = 0;
    VecSubTo(&r, (Vector3 *)o->m_64, pos);
    VecSubTo(&t, &v, &u);
    dot = VecDotFix(&r, &t);
    VecDotFix(pu, &w);
    len = VecLength(&r);
    flag = 0;
    if (dot > 0x400) {
        flag = 1;
    } else if (dot > 0 && len < 0x5000) {
        flag = 1;
    } else if (VecDotFix(&r, &u) < 0 && len < 0x3000) {
        flag = 1;
    }
    VecCopyL41(&w, &r);
    if (!flag) {
        return;
    }
    e = u;
    VecSub(&e, &v);
    if (VecDotFix(&e, &w) < 0) {
        int l = VecLength(&e);

        if (gRace->m_race->m_10->m_state == 7) {
            lim = l;
            lim <<= 3;
        } else {
            lim = l;
            lim <<= 1;
        }
        if (lim > 0x40000) {
            lim = 0x40000;
        }
    } else {
        lim = 0;
    }
    if (lim < 0x4000) {
        lim = 0x4000;
    }
    VecNegTo(&n, &u);
    VecNormalize(&n);
    VecPerpY(&side, &n);
    {
        int p = (VecDotFix(&n, &w) << 12) / lim;
        int q = (VecDotFix(&side, &w) << 12) / 0x3000;

        s1 = MathSqrt(q * q + p * p);
    }
    if (s1 < 0xD55) {
        s1 = 0xD55;
    }
    {
        int c = s1 > 0x1000 ? 0x1000 : s1;

        if (c < o->m_198) {
            o->m_198 = c;
        }
    }
    if (!s1) {
        s1 = 1;
    }
    s1 = 0x1000000 / s1;
    f = u;
    s1 *= 10000;
    s1 >>= 12;
    VecNormalize(&f);
    VecMul(&f, VecDotFix(&f, &w));
    VecShr(&f, 12);
    VecSub(&w, &f);
    if (k < s1) {
        s1 = k;
    } else if (s1 < -k) {
        s1 = -k;
    }
    pw = &w;
    VecNormalize(pw);
    VecMul(pw, s1);
    VecShr(pw, 12);
    w.vy = 0;
    h.vx = u.vz;
    h.vy = 0;
    h.vz = -u.vx;
    if (VecDotFix(&h, pw) > 0) {
        dst = &o->m_180;
    } else {
        dst = &o->m_18C;
    }
    if (other && a >= sp + 0x800) {
        VecShrToV(&h, pw, 2);
        VecAdd(&o->m_174, &h);
        VecShrToV(&h, pw, 2);
        VecAdd(dst, &h);
    } else {
        VecAdd(&o->m_174, pw);
        VecAdd(dst, pw);
    }
    hi = 0x2000;
    lo = 0x1000;
    if (other && other->m_59) {
        if (gRace->m_race->m_10->m_state == 2) {
            hi = 0x2800;
        } else {
            hi = 0x4000;
        }
        lo = 0x1800;
    }
    if (sp > 0x1000 && len < hi) {
        int c = VecDotFix(&e, &w);

        if (sa && c < 0) {
            Vector3 *q;
            int l;
            Vector3 *px;

            h = v;
            VecNormalize(&h);
            l = VecLength(&u);
            q = &o->m_19C;
            VecCopyL41(q, &h);
            VecMul(q, l >> 4);
            VecShr(q, 8);
            px = &x;
            VecNegTo(&g, &u);
            VecAddToV(px, &g, q);
            VecCopyL41(q, &x);
            if (lo < len) {
                VecMulFix(q, ((hi - len) << 12) / (hi - lo));
            }
            VecShrToV(px, q, 4);
            VecCopy41(&o->m_1A8, &x);
        }
    }
}

void func_800642D0(Obj41 *o) {
    if (++o->m_15C > 16) {
        o->m_15C = 16;
    }
    o->m_160 <<= 2;
    o->m_160 |= o->m_158 & 3;
}

void MatRotationSV_41(void *o, short *v) {
    MatRotation(o, v[0], v[1], v[2]);
}

/* The constructor: the base's, the vtable, eight elements with empty constructors, its fields. */
Obj41 *func_80064340(Obj41 *o) {
    int *v;
    short *w;
    u8 *q;
    int j;

    func_80062E40(o);
    o->m_50 = &D_800C7684;
    q = (u8 *)o;
    j = 7;
    do {
        q += 4;
    } while (--j != -1);
    v = o->m_64;
    w = o->m_70;
    o->m_59 = 0;
    o->m_5A = 0;
    v[0] = 0;
    v[1] = 0;
    v[2] = 0;
    w[0] = 0;
    w[1] = 0;
    w[2] = 0;
    func_800643E4(o);
    D_800CB44C = 0;
    return o;
}

void func_800643BC(Obj41 *o, int f) {
    o->m_50 = &D_800C7684;
    func_80062EEC(o, f);
}

static inline void SetSVec41(SVec41 *v, int x, int y, int z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void SetVec41(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// A matrix's translation set, all three loads first
static inline void SetTrans41(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

// A rotation matrix from three angles, its translation cleared
static inline void Rot41(MATRIX *m, SVec41 *a, int x, int y, int z) {
    SetSVec41(a, x, y, z);
    MatRotationSV_44(m, a);
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
}

// A matrix's translation
static inline Vector3 *MatTrans41(MATRIX *m) {
    return (Vector3 *)m->t;
}

static inline void Angles41(Obj41 *o) {
    MATRIX m1;
    MATRIX m2;
    MATRIX m3;
    SVec41 a;
    MATRIX m4;
    SVec41 b;
    MATRIX m5;
    SVec41 c;
    short *p = o->m_70;

    o->m_298 = p[0];
    o->m_29C = p[1];
    o->m_2A0 = p[2];
    Rot41(&m3, &a, 0, o->m_29C, 0);
    Rot41(&m4, &b, -o->m_298, 0, 0);
    MatMul(&m3, &m4, &m2);
    VecRotateGte((Vector3 *)m4.t, (Vector3 *)m2.t);
    VecAdd(MatTrans41(&m2), (Vector3 *)m3.t);
    Rot41(&m5, &c, 0, 0, -o->m_2A0);
    MatMul(&m2, &m5, &m1);
    VecRotateGte((Vector3 *)m5.t, (Vector3 *)m1.t);
    VecAdd((Vector3 *)m1.t, MatTrans41(&m2));
    o->m_2A4 = m1;
}

/* The matrix from the angles (y, then x, then z), the forward vector through it, the positions kept. */
void func_800643E4(Obj41 *o) {
    Angles41(o);
    {
        Vector3 out;
        Vector3 v;
        MATRIX *m = &o->m_2A4;
        Vector3 *po = &out;

        SetVec41(&v, 0, 0, 0x1000);
        VecRotate(m, &v, po);
        VecAdd(po, MatTrans41(&o->m_2A4));
        VecCopyL41(&o->m_2FC, po);
        VecCopyL41(&o->m_2E4, &o->m_2FC);
        m->t[2] = 0;
        m->t[1] = 0;
        m->t[0] = 0;
        SetTrans41(m, (Vector3 *)o->m_64);
        VecCopyL41(&o->m_26C, &o->m_78);
        VecCopyL41(&o->m_78, (Vector3 *)o->m_64);
    }
}

extern "C" {
extern int D_800CB42C;
void func_80062FB4(Obj41 *o);
void func_800671EC(Obj41 *o);
int CollPosMove(St41 *s, Vector3 *v);
int CollFaceHeight(Kind41 *k, Vector3 *v, int a);
void func_80064608(Obj41 *o, CModuleMr3 *g);
}

static inline void VecZero41(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// Zeroed last field first
static inline void VecZeroR41(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

static inline void Ident41(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][2] = 0;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][2] = 0;
    m->m[1][0] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][1] = 0;
    m->m[2][0] = 0;
}

/* The model's reset: its motion state (chunk_42's func_800672F0's stores and more), its state on
 * the floor, its lane from the race's kind and its index. The -1 for 0x400 is stored last before
 * the matrices (the original sets it in $v1 above the stores through 0x318's address), and
 * CollPosMove returns an int (0x220's reload after it in $v1). */
void func_80064608(Obj41 *o, CModuleMr3 *g) {
    MATRIX *m;

    func_80062FB4(o);
    func_800671EC(o);
    o->m_44C = 0;
    o->m_444 = 0;
    o->m_448 = 0;
    o->m_440 = 0x1000;
    o->m_454 = 0;
    o->m_458 = 0;
    o->m_278 = 0;
    VecCopyL41(&o->m_78, (Vector3 *)o->m_64);
    VecCopyL41(&o->m_26C, &o->m_78);
    o->m_2A0 = 0;
    o->m_29C = 0;
    o->m_298 = 0;
    VecZero41(&o->m_27C);
    VecZero41(&o->m_30C);
    VecZero41(&o->m_318);
    m = &o->m_2A4;
    o->m_338 = 0;
    o->m_344 = 0;
    o->m_348 = 0;
    o->m_354 = 0;
    o->m_350 = 0;
    o->m_34C = 0;
    o->m_358 = 0;
    o->m_35C = 0;
    o->m_35E = 0;
    o->m_294 = 0;
    o->m_28C = 0;
    o->m_370 = 0;
    o->m_3F4 = 0;
    o->m_3F8 = 0;
    o->m_3FC = 0;
    o->m_400 = -1;
    Ident41(m);
    m->t[0] = m->t[1] = m->t[2] = 0;
    VecZeroR41(&o->m_2E4);
    VecZeroR41(&o->m_2F0);
    VecZeroR41(&o->m_2FC);
    o->m_324 = 0;
    VecZeroR41(&o->m_328);
    o->m_340 = 0;
    o->m_33C = 0;
    o->m_374 = 0;
    o->m_410 = 0;
    SetV41(&o->m_404, 0xCDCDCDCD, 0xCDCDCDCD, 0xCDCDCDCD);
    o->m_420 = 0;
    o->m_424 = 0;
    Ident41(&o->m_2C4);
    D_800CB42C = 0;
    o->m_428 = 0;
    o->m_36C = 0;
    o->m_37C = 0;
    o->m_380 = 0;
    o->m_42C = 0;
    o->m_434 = 0;
    o->m_438 = o->m_478 * 1000;
    o->m_43C = o->m_47C * 1000;
    o->m_308 = 0;
    if (o->m_220) {
        Vector3 p;

        o->m_220->m_00 = 0;
        o->m_220->m_04 = 0;
        VecCopyL41(&o->m_220->m_08, (Vector3 *)o->m_64);
        p = *(Vector3 *)o->m_64;
        CollPosMove(o->m_220, &p);
        if (o->m_220->m_00) {
            o->m_64[1] = CollFaceHeight(o->m_220->m_00, &p, 0);
        }
    }
    o->m_490 = 6;
    o->m_384 = 1;
    if (g->m_3EC->m_14 && o->m_54) {
        if (o->m_3F0 == 3 || o->m_3F0 == 7 || o->m_3F0 == 8) {
            switch (g->m_3EC->m_14) {
            case 1:
                o->m_210 = 0;
                break;
            case 2:
                if (o->m_450 == 0 || o->m_450 == 2) {
                    o->m_210 = 1;
                } else {
                    o->m_210 = 0;
                }
                break;
            default:
                o->m_210 = (o->m_54->m_08 + 1) % g->m_3EC->m_14;
                break;
            }
        } else {
            switch (g->m_3EC->m_14) {
            case 1:
                o->m_210 = 0;
                break;
            case 2:
                if (o->m_450 == 1 || o->m_450 == 2) {
                    o->m_210 = 0;
                } else {
                    o->m_210 = 1;
                }
                break;
            case 4:
                switch (o->m_450) {
                case 0:
                    o->m_210 = 2;
                    break;
                case 1:
                    o->m_210 = 0;
                    break;
                case 2:
                    o->m_210 = 1;
                    break;
                case 3:
                    o->m_210 = 3;
                    break;
                }
                break;
            default:
                o->m_210 = o->m_54->m_08 % g->m_3EC->m_14;
                break;
            }
        }
    }
    VecZero41(&o->m_164);
    o->m_170 = 0;
    o->m_498 = 0;
    o->m_494 = 0;
    {
        int k = MODE41(o->m_54)->m_3EC;

        if (k > 0) {
            if (k < 5) {
                o->m_58 = 1;
            } else if (k < 7) {
                o->m_58 = 0;
            }
        }
    }
}

void func_80064AA0(Obj41 *o, CModuleMr3 *g, RaceEntry *b, int k) {
    int f, h, top;
    int v;

    if (MODE41(b)->m_3EC == 5) {
        o->m_334 = 700;
    } else {
        o->m_334 = 350;
    }
    switch (D_800D5F30) {
    case 0:
        f = g->m_3EC->m_174[0] + D_800D5F4C;
        break;
    case 1:
        f = g->m_3EC->m_174[1] + D_800D5F4C;
        break;
    default:
        f = g->m_3EC->m_174[2] + D_800D5F4C;
        break;
    }
    if (f < 0x199) {
        f = 0x199;
    }
    h = 0x2000 - f;
    o->m_45C = MULSHIFT(((Mot41 *)g->m_390)[k].m_0C, f, 12);
    o->m_460 = ((Mot41 *)g->m_390)[k].m_10;
    o->m_470 = MULSHIFT(((Mot41 *)g->m_390)[k].m_14, f, 12);
    o->m_46C = MULSHIFT(((Mot41 *)g->m_390)[k].m_08, f, 12);
    top = MULSHIFT(((Mot41 *)g->m_390)[k].m_00, f, 12);
    o->m_464 = top;
    o->m_468 = ((Mot41 *)g->m_390)[k].m_04;
    o->m_474 = ((Mot41 *)g->m_390)[k].m_18;
    o->m_478 = MULSHIFT(((Mot41 *)g->m_390)[k].m_1C, h, 12);
    o->m_47C = MULSHIFT(((Mot41 *)g->m_390)[k].m_20, h, 12);
    o->m_480 = MULSHIFT(((Mot41 *)g->m_390)[k].m_24, f, 12);
    o->m_484 = MULSHIFT(((Mot41 *)g->m_390)[k].m_28, f, 12);
    o->m_488 = MULSHIFT(((Mot41 *)g->m_390)[k].m_2C, f, 12);
    o->m_48C = ((Mot41 *)g->m_390)[k].m_30;
    o->m_118 = top;
    D_800CB450 = MULSHIFT(g->m_3EC->m_138, f, 12);
    D_800CB474 = MULSHIFT(g->m_3EC->m_13C, f, 12);
    D_800CB468 = g->m_3EC->m_groupCount;
    D_800CB430 = g->m_3EC->m_140;
    D_800CB438 = g->m_3EC->m_144;
    D_800CB45C = g->m_3EC->m_148;
    D_800CB460 = g->m_3EC->m_14C;
    D_800CB458 = MULSHIFT(g->m_3EC->m_150, h, 12);
    D_800CB448 = MULSHIFT(g->m_3EC->m_154, f, 12);
    D_800CB454 = g->m_3EC->m_158;
    D_800CB428 = g->m_3EC->m_15C;
    D_800CB43C = g->m_3EC->m_160;
    D_800CB434 = g->m_3EC->m_164;
    D_800CB444 = MULSHIFT(g->m_3EC->m_168, f, 12);
    D_800CB440 = MULSHIFT(g->m_3EC->m_16C, f, 12);
    D_800CB464 = MULSHIFT(g->m_3EC->m_170, f, 12);
    switch (MODE41(o->m_54)->m_3EC) {
    case 1:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 1;
        break;
    case 2:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 1;
        break;
    case 3:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 1;
        break;
    case 4:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 1;
        break;
    case 5:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 0;
        break;
    case 6:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 0;
        break;
    }
    {
        int r = g->m_race->m_10->m_state;

        o->m_450 = k;
        o->m_3F0 = r;
    }
}

int func_80065044(Obj41 *o, int i, int j, int k, int s, int max, Track *t) {
    int v = ((TrackLine *)((j << 5) + (u8 *)t->m_lists[i].m_lines[k]))->m_0E << 11;
    int b = o->m_468;
    int r;

    if (b < v) {
        v = (s * ((v - b) >> 2) >> 10) + b;
    }
    r = v;
    if (o->m_3F0 == 7) {
        r <<= 1;
    }
    if (o->m_494 & 1) {
        r >>= 1;
    }
    if (max < r) {
        r = max;
    }
    return r;
}

// A point of a section moved sideways to its lane
static inline void LanePt41(TrackGateList *r, int i, int k, Vector3 *out, Vector3 *d) {
    VecCopyL41(out, &r->m_gates[i].m_pos);
    d->vx = gSinCosTable[(r->m_gates[i].m_heading - 0x400) & 0xFFF][1];
    d->vy = 0;
    d->vz = gSinCosTable[(r->m_gates[i].m_heading - 0x400) & 0xFFF][0];
    VecMul(d, r->m_lines[k][i].m_offset << 9);
    VecShr(d, 12);
    VecAdd(out, d);
}

/* Two sections' lane points and their height difference over the distance. */
void func_800650F8(Obj41 *o, int *out, Track *t) {
    if (out) {
        int i = o->m_1F8;
        int h0 = t->m_lists[o->m_1F4].m_lines[o->m_210][i].m_0E << 11;
        int h1 = t->m_lists[o->m_1FC].m_lines[o->m_210][o->m_200].m_0E << 11;
        Vector3 p, q, d;
        int k;

        if (h0 == h1) {
            *out = 0;
            return;
        }
        LanePt41(&t->m_lists[o->m_1F4], i, o->m_210, &p, &d);
        LanePt41(&t->m_lists[o->m_1FC], o->m_200, o->m_210, &q, &d);
        k = (h1 - h0) * ((h0 + h1) >> 1);
        VecSubTo(&d, &q, &p);
        k /= VecLength(&d);
        *out = k;
        if (D_800CB448 < k) {
            *out = D_800CB448;
        }
    }
}
