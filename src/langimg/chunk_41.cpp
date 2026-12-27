#include "common.h"
#include "match.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/race.h"
#include "langimg/mr3.h"
#include "langimg/timer.h"
#include "langimg/cobjet.h"
#include "langimg/vtable.h"
#include "langimg/motobase.h"

/* The game's code built with GCC 2.91.66: a bike's model object's base class, the class
 * CobjetMotoHumain derives from (docs/source_files.md). One original file: the old chunk_38's
 * tail and chunk_41's head, from the constructor (0x80062E40) to this file's copy of
 * MatRotationSV (an inline, written at the end of the file). Its data is the three tables of
 * speeds and the class's vtable (0x800C7644-0x800C7684). */

void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");

void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

extern "C" {
// The race module's mode, as func_80063A68 reads it off an entry
struct Mode41 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
// An entry's bike and its mode (race.h's RaceEntry::m_bike is the bike's base, RaceEntryX, and
// m_2C is untyped)
#define BIKE41(e) ((MotoBase *)(e)->m_bike)
#define MODE41(e) ((Mode41 *)(e)->m_2C)
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_41(void *o, short *v);
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)

extern short D_800C7644; // three tables of speeds, by kind
extern short D_800C7650;
extern short D_800C765C;
extern int D_800C766C; // the vtable
}

extern Cobjet *CobjetCtor40(Cobjet *o) asm("__6Cobjet");
extern void CobjetDtor40(Cobjet *o, int f) asm("_._6Cobjet");

static inline void VecSet40(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void VecZero40(Vector3 *v) {
    v->vz = 0;
    v->vy = 0;
    v->vx = 0;
}

static inline void SVecZero40(short *v) {
    v[2] = 0;
    v[1] = 0;
    v[0] = 0;
}

static inline void VecCopyL40(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The constructor. */
MotoBase *func_80062E40(MotoBase *o) {
    CobjetCtor40((Cobjet *)o);
    o->m_vtable = &D_800C766C;
    o->m_5A = 1;
    o->m_topSpeed = 0x1E000;
    o->m_59 = 0;
    o->m_54 = 0;
    o->m_spinTime = 0;
    o->m_spin = 0;
    o->m_108 = 0;
    o->m_rearColl = 0;
    o->m_frontColl = 0;
    o->m_228 = 0;
    o->m_224 = 0;
    o->m_bodyColl = 0;
    o->m_cockpitPitch = 0;
    o->m_flags |= 0x1000000;
    VecZero40(&o->m_pos);
    SVecZero40(&o->m_rx);
    func_80062FB4(o);
    return o;
}

/* The destructor: the five states freed. */
void func_80062EEC(MotoBase *o, int f) {
    o->m_vtable = &D_800C766C;
    if (o->m_bodyColl) {
        CollPosDelete(o->m_bodyColl, 3);
        o->m_bodyColl = 0;
    }
    if (o->m_224) {
        CollPosDelete(o->m_224, 3);
        o->m_224 = 0;
    }
    if (o->m_228) {
        CollPosDelete(o->m_228, 3);
        o->m_228 = 0;
    }
    if (o->m_frontColl) {
        CollPosDelete(o->m_frontColl, 3);
        o->m_frontColl = 0;
    }
    if (o->m_rearColl) {
        CollPosDelete(o->m_rearColl, 3);
        o->m_rearColl = 0;
    }
    CobjetDtor40((Cobjet *)o, f);
}

/* Everything moving reset. */
void func_80062FB4(MotoBase *o) {
    o->m_sinceCrash = 10000;
    o->m_108 = 0;
    o->m_sinceHit = 10000;
    o->m_spinTime = 0;
    VecZero40(&o->m_lastPos);
    VecZero40(&o->m_9C);
    VecZero40(&o->m_B4);
    VecSet40(&o->m_FC, 0, 0x1000, 0);
    VecSet40(&o->m_138, 0, 0x1000, 0);
    o->m_158 = 3;
    o->m_160 = 0;
    o->m_15C = 0;
    o->m_154 = 0;
    o->m_offRoad = 0;
    o->m_144 = 0;
    o->m_14D = 0;
    o->m_14E = 0;
    VecZero40(&o->m_164);
    VecZero40(&o->m_174);
    VecZero40(&o->m_180);
    VecZero40(&o->m_18C);
    VecZero40(&o->m_19C);
    VecZero40(&o->m_1A8);
    o->m_198 = 0;
    o->m_170 = 0;
    o->m_61 = 0;
    func_800630D8(o);
    RacePosInit(&o->m_1B4);
}

void func_800630D8(MotoBase *o) {
    o->m_spin = 0;
    o->m_frontWheelAngle = 0;
    o->m_frontWheelRate = 0;
    o->m_rearWheelAngle = 0;
    o->m_rearWheelRate = 0;
    o->m_E4 = 0;
    o->m_10C = 0;
    o->m_110 = 0;
    VecZero40(&o->m_11C);
    // A workaround (the permuter's): with o stepped and back, the vector's address takes $v0 and
    // the first 0x199 is loaded after its stores, as in the original; without it GCC loads the
    // constant first and the address goes to $v1 (13 off).
    o++;
    o--;
    o->m_12E = 0x199;
    o->m_130 = o->m_134 = 0x199;
    o->m_158 = 3;
    o->m_128 = 0;
    o->m_accel = 0;
    o->m_offRoad = 0;
    o->m_12C = 0;
    o->m_154 = 0;
    o->m_CC = 0;
    o->m_D0 = 0;
    o->m_F8 = 0;
    o->m_throttleHeld = 0;
    o->m_148 = 0;
    o->m_braking = 1;
    o->m_14C = 0;
    VecZero40(&o->m_84);
    func_800631A4(o);
    o->m_60 = o->m_5F;
    o->m_5C = 0;
    o->m_5D = 0;
    o->m_5E = 0;
    o->m_5F = 0;
}

/* The current values kept as the last ones. */
void func_800631A4(MotoBase *o) {
    VecCopyL40(&o->m_A8, &o->m_9C);
    VecCopyL40(&o->m_C0, &o->m_B4);
    o->m_114 = o->m_110;
    o->m_12D = o->m_12C;
    o->m_14B = o->m_braking;
    o->m_159 = o->m_158;
    if (o->m_rearColl && o->m_rearColl->m_face) {
        o->m_150 = func_80063A30(o);
    } else {
        o->m_150 = 0;
    }
}

void func_80063250(MotoBase *o) {
    int v;
    int i;
    short *t;
    int s;

    o->m_accel = (o->m_110 - o->m_114) / gTimerFrameMs;
    if (o->m_110 <= o->m_114) {
        o->m_braking = 1;
        o->m_throttleHeld = 0;
        o->m_148 = 0;
    } else {
        o->m_braking = 0;
        o->m_throttleHeld = 1;
        o->m_148 = 1;
    }
    v = o->m_110 / (o->m_topSpeed / 4096);
    if (v >= 0x1000) {
        v = 0xFFF;
    }
    i = 1;
    if (o->m_58 == 0) {
        t = &D_800C7644;
    } else if (o->m_58 == 1) {
        t = &D_800C7650;
    } else {
        t = &D_800C765C;
    }
    while (*t < v) {
        t++;
        i++;
    }
    o->m_12C = i;
    s = v * *t / 4096;
    o->m_130 = s;
    o->m_132 = o->m_130 = o->m_12E + (0x1000 - o->m_12E) * o->m_130 / 4096;
}

// VecShrTo returns its destination, but this caller was built against a void declaration
// (with the pointer return, the last copy's $v0 and $v1 swap)
void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");

/* 0x84 = ((0x64 - 0x78) * (gTimerFrameRate >> 6)) >> 6, per component. */
void func_80063398(MotoBase *o) {
    Vector3 c;
    Vector3 b;
    Vector3 a;
    Vector3 *pa = &a;
    Vector3 *pb = &b;

    VecSubTo(pa, &o->m_pos, (Vector3 *)&o->m_lastPos);
    VecMulTo(pb, pa, gTimerFrameRate >> 6);
    VecShrToV(&c, pb, 6);
    VecCopyL40(&o->m_84, &c);
}

int func_80063428(MotoBase *o) {
    return o->m_CC;
}

void func_80063434(MotoBase *o, int v) {
    o->m_CC = v;
}

int func_8006343C(MotoBase *o) {
    return o->m_D0;
}

void func_80063448(MotoBase *o, int v) {
    o->m_D0 = v;
}

/* The angle in 4096ths of a turn. */
int func_80063450(MotoBase *o) {
    return (o->m_D0 << 12) / 25736;
}

// An empty method in two vtables: its vector, passed by value in $a1-$a3,
// goes to its stack home (the stores are ordinary insns, so one fills the
// jr delay slot). A varargs function saves $a0 too.
void func_8006347C(MotoBase *o, Vector3 v) {
}

void func_8006348C(MotoBase *o, int *a, int *b) {
    if (a) {
        *a = o->m_1B4.m_sec1;
    }
    if (b) {
        *b = o->m_1B4.m_pt1;
    }
}

// A vector copied with all three loads first (chunk_46's VecCopyL)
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
static inline CollFace *Cell41At(CollSurface *g, Vector3 *p) {
    CollFace *c = 0;
    int k = CollSurfaceFindFace(g, p, 0, 0);

    if (k != -1) {
        c = &g->m_faces[k];
    }
    return c;
}

// A state given a new cell (the old one kept) and position
static inline void Push41(CollPos *s, CollFace *c, Vector3 *p) {
    CollFace *old = s->m_face;

    s->m_face = c;
    s->m_lastFace = (int)old;
    VecCopyL41(&s->m_pos, p);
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
void func_800634BC(MotoBase *o, CollSurface *g) {
    Vector3 p;
    MATRIX m;
    MATRIX r;
    Vector3 out;
    Vector3 v;
    Vector3 w;
    Vector3 w2;
    CollFace *c;
    Vector3 *pos;
    Vector3 *mt;
    Vector3 *po;

    o->m_61 = 0;
    p = o->m_pos;
    pos = &o->m_pos;
    c = Cell41At(g, &p);
    Push41(o->m_bodyColl, c, &p);
    MatRotationSV_41(&r, &o->m_rx);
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
    Push41(o->m_frontColl, c, &p);
    SetV41(&w2, 0, 0, 0x147A);
    Mul41(&m, &w2, &v);
    Add41(&v, mt);
    VecSubTo(&out, pos, &v);
    VecCopyL41(&p, &out);
    c = Cell41At(g, &p);
    Push41(o->m_228, c, &p);
    Push41(o->m_rearColl, c, &p);
}

static inline void StCopy41(CollPos *d, CollPos *s) {
    d->m_face = s->m_face;
    d->m_lastFace = s->m_lastFace;
    VecCopyL41(&d->m_pos, &s->m_pos);
    VecCopyL41(&d->m_14, &s->m_14);
}

/* The states copied from s. */
void func_80063848(MotoBase *d, MotoBase *s) {
    StCopy41(d->m_bodyColl, s->m_bodyColl);
    StCopy41(d->m_224, s->m_224);
    StCopy41(d->m_228, s->m_228);
    StCopy41(d->m_rearColl, s->m_rearColl);
    StCopy41(d->m_frontColl, s->m_frontColl);
}

int func_80063A04(MotoBase *o) {
    int r = 0;

    if (o->m_frontColl && o->m_frontColl->m_face) {
        r = o->m_frontColl->m_face->m_surface;
    }
    return r;
}

int func_80063A30(MotoBase *o) {
    int r = 0;

    if (o->m_rearColl && o->m_rearColl->m_face) {
        r = o->m_rearColl->m_face->m_surface;
    }
    return r;
}

int func_80063A5C(MotoBase *o) {
    return o->m_134;
}

/* Each bike of mode 2 in turn: the others within range ahead and behind passed to func_80063C60. */
void func_80063A68(MotoBase *o, CModuleMr3 *g) {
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
            RacePos *at;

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

            if (t->m_enabled && (ta = t, o->m_1B4.m_next)) {
                RaceEntry *b = o->m_1B4.m_prev;
                MotoBase *p;
                int d;

                at = &o->m_1B4;
                while (p = BIKE41(b), d = TrackGap(ta, at, &p->m_1B4), d <= t->m_38) {
                    if (d < -0x1FFF) {
                        break;
                    }
                    {
                        int *pos = (int *)&p->m_pos;
                        u8 *vel = (u8 *)&p->m_11C;
                        int sp = p->m_10C;

                        func_80063C60(o, pos, vel, sp, k, p, d);
                    }
                    b = p->m_1B4.m_prev;
                    if (b == o->m_54) {
                        break;
                    }
                    ta = t; // $a0 again for the next TrackGap (the call above took it)
                }
                b = o->m_1B4.m_next;
                while (p = BIKE41(b), d = TrackGap(t, at, &p->m_1B4), d <= t->m_38) {
                    if (d <= 0) {
                        break;
                    }
                    {
                        int *pos = (int *)&p->m_pos;
                        u8 *vel = (u8 *)&p->m_11C;
                        int sp = p->m_10C;

                        func_80063C60(o, pos, vel, sp, k, p, d);
                    }
                    b = p->m_1B4.m_next;
                    if (b == o->m_54) {
                        break;
                    }
                }
            }
        }
        o = BIKE41(o->m_1B4.m_next);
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
void func_80063C60(MotoBase *o, int *pos_p, u8 *dir_p, int a, int k, MotoBase *other, int d) {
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
    w = o->m_pos;
    pu = &u;
    VecMulTo(&d2, &dn, 2);
    VecAddToV(&u, pos, &d2);
    VecSub(&w, &u);
    w.vy = 0;
    if (d < 0) {
        w.vx = -w.vx;
        w.vz = -w.vz;
    }
    u = o->m_11C;
    u.vy = 0;
    v = *dir;
    v.vy = 0;
    VecSubTo(&r, &o->m_pos, pos);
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

void func_800642D0(MotoBase *o) {
    if (++o->m_15C > 16) {
        o->m_15C = 16;
    }
    o->m_160 <<= 2;
    o->m_160 |= o->m_158 & 3;
}

void MatRotationSV_41(void *o, short *v) {
    MatRotation(o, v[0], v[1], v[2]);
}

/* The file's data (0x800C7644): the three tables of speeds, then the vtable. */
short D_800C7644_def[6] __asm__("D_800C7644") = {0x07D7, 0x0999, 0x0B85, 0x0D47, 0x0F33, 0x1000};
short D_800C7650_def[6] __asm__("D_800C7650") = {0x0666, 0x0999, 0x0B85, 0x0DEB, 0x1000, 0x0000};
short D_800C765C_def[8] __asm__("D_800C765C") = {0x0666, 0x08CC, 0x0C00, 0x0EB8, 0x1000, 0, 0, 0};

extern "C" {
// clang-format off
VtEntry D_800C766C_def[3] __asm__("D_800C766C") = {VT_NONE, VT_FUNC(func_80062EEC), VT_FUNC(func_8006347C)};
// clang-format on
}
