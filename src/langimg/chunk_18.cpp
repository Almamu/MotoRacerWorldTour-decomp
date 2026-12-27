#include "common.h"
#include "psyq.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/seq.h"
#include "langimg/menu.h"
#include "match.h"

/* The game's code built with GCC 2.91.66 (docs/matching/issue-19-langimg-chunk18.md). */

extern "C" {
struct Sound18 {
    void *m_00;
};
// A point of a shape (0x54 bytes)
struct Pt18 {
    int m_00;
    Vector3 m_04; // in the shape
    Vector3 m_10; // placed
    Vector3 m_1C;
    int m_28;
    u8 m_2C[4];
    int m_30;
    struct Sound18 m_34; // its ground
    u8 m_38[0x10];
    Vector3 m_48; // the ground's normal
};
// A shape placed by its matrix
struct Shape18 {
    Pt18 *m_00;
    s8 m_04; // how many points
    u8 m_05;
    s8 m_06; // how many touched last frame
    u8 m_07;
    SVECTOR m_08; // its spin
    SVECTOR m_10;
    Vector3 m_18;
    u8 m_24[0x14];
    Vector3 m_38; // last frame's position
    Vector3 m_44; // its centre
    Vector3 m_50; // its speed
    u8 m_5C[4];
    MATRIX m_60;
    MATRIX m_80;
    u8 m_A0[0x21];
    s8 m_C1;
    s8 m_C2; // touching
    s8 m_C3; // touching more points than last frame
    u8 m_C4[4];
    Vector3 m_C8;
    Vector3 m_D4; // its speed
    int m_E0;
    int m_E4;
    Vector3 m_E8;
    MATRIX m_F4;
    MATRIX m_114;
    Sound18 m_134;
    u8 m_138[0x10];
    Vector3 m_148; // the ground's normal
    struct Bike18 *m_154;
    Sound18 *m_158;
    Vector3 m_15C;
    s8 *m_168;
    s8 m_16C;
    u8 m_16D, m_16E, m_16F;
    u8 m_170, m_171, m_172, m_173;
};
struct Ref18 {
    u8 m_00[0x10];
    int m_10;
};
struct Chan18 {
    u8 m_00[4];
    Ref18 *m_04;
    u8 m_08[4];
    int m_0C;
    u8 m_10[0x26];
    u16 m_36;
};
struct Anim18 {
    u8 m_00[0x100];
    Chan18 m_100;
    u8 m_138[4];
    Vector3 *m_13C;
    u8 m_140[0x7C];
    Vector3 *m_1BC;
};
struct Lim18 {
    u8 m_00[0x1C];
    s16 m_1C;
};
// Three signed 10-bit values in a word
struct Pack18 {
    int x : 10;
    int y : 10;
    int z : 10;
};
struct Bits18 {
    u8 m_00[8];
    Pack18 m_08;
    Pack18 m_0C;
};
struct Pose18 {
    u8 m_00[0x10];
    SVECTOR m_10;
    SVECTOR m_18;
};
struct Rig18 {
    u8 m_00[4];
    Bits18 *m_04;
    u8 m_08[8];
    Pose18 *m_10;
};
struct Slot18 {
    u8 m_00[4];
    Lim18 *m_04;
    Anim18 *m_08;
    u8 m_0C[0x28];
    u8 m_34;
};
struct Body18 {
    u8 m_00[0x64];
    Vector3 m_64;
};
struct Bike18 {
    u8 m_00[0x30];
    Body18 *m_30;
    u8 m_34[0x155];
    s8 m_189;
    u8 m_18A[0x19E];
    Slot18 m_328;
    u8 m_360[0x10];
    Rig18 m_370;
};

struct Own18 {
    u8 m_00[0x154];
    Bike18 *m_154;
    Sound18 *m_158;
    u8 m_15C[0x13];
    u8 m_16F[5];
};

int CollPosMove(Sound18 *s, Vector3 *v);
int CollFaceHeight(void *s, Vector3 *v, Vector3 *n);
void func_80096E28(void *e, Vector3 *out, int shift);
void func_80035518(Shape18 *o);

void func_8003674C(Shape18 *o);
void func_80036850(Own18 *o);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_18(void *a, SVECTOR *v);
}

static inline void VecCopyL18(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline int Abs18(int x) {
    return x < 0 ? -x : x;
}

// The matrix is reached through a pointer (its translation at 0x14), the
// outer loop is a do-while (with the goto form the saved registers rotated)
// and the hit flag is set after its call. Each axis of the push keeps the
// larger in size of the old and the new, written out (as an inline taking
// both the registers of the old and the new were swapped).
void func_80035518(Shape18 *o) {
    MATRIX *m = &o->m_60;
    Vector3 pos, acc, a, b, c, d;
    int moved, iter;
    Pt18 *p;
    int i;

    {
        int x = m->t[0];
        int y = m->t[1];
        int z = m->t[2];

        iter = 0;
        pos.vx = x;
        pos.vy = y;
        pos.vz = z;
    }
    do {
        p = o->m_00;
        moved = 0;
        acc.vx = 0;
        acc.vy = 0;
        acc.vz = 0;
        for (i = 0; i < o->m_04; i++, p++) {
            int k, hit;

            k = 0;
            do {
                int r;

                hit = 0;
                {
                    int x = p->m_10.vx;
                    int y = p->m_10.vy;
                    int z = p->m_10.vz;

                    a.vx = x;
                    a.vy = y;
                    a.vz = z;
                    b.vx = x;
                    b.vy = y;
                    b.vz = z;
                }
                r = CollPosMove(&p->m_34, &a);
                if (r == -1) {
                    int h = CollFaceHeight(p->m_34.m_00, &a, &p->m_48);

                    VecShr(&p->m_48, 12);
                    if (a.vy < h) {
                        hit = 2;
                        a.vy = h;
                    }
                } else {
                    func_80096E28((char *)p->m_34.m_00 + (r * 4 + 0x1C), &p->m_48, 14);
                    hit = 1;
                }
                VecSubTo(&c, &b, &a);
                k++;
            } while (0x19000 < VecLength(&c) && k < 50);
            if (hit) {
                int l;

                VecShrTo(&c, &p->m_48, 2);
                VecCopyL18(&p->m_1C, &c);
                VecSubTo(&c, &b, &a);
                l = VecDotFix(&c, &p->m_1C) - 10;
                d = p->m_1C;
                VecMul(&d, l + (l >> 3));
                VecShr(&d, 12);
                VecSub(&c, &d);
                VecAdd(&a, &c);
                p->m_00 = 1;
                VecSub(&a, &b);
                acc.vx = Abs18(a.vx) > Abs18(acc.vx) ? a.vx : acc.vx;
                acc.vy = Abs18(a.vy) > Abs18(acc.vy) ? a.vy : acc.vy;
                acc.vz = Abs18(a.vz) > Abs18(acc.vz) ? a.vz : acc.vz;
                moved++;
            }
        }
        iter++;
        p = o->m_00;
        for (i = 0; i < o->m_04; i++, p++) {
            VecAdd(&p->m_10, &acc);
        }
        VecAdd(&pos, &acc);
    } while (moved && iter < 3);
    {
        Vector3 *s = &pos;
        int x = s->vx;
        int y = s->vy;
        int z = s->vz;

        m->t[0] = x;
        m->t[1] = y;
        m->t[2] = z;
    }
}

extern "C" {
void func_80035904(Shape18 *o);
}

// The shape's spin as a rotation into r. Group D74: as an inline, &r is built again at the call
// (written in the case, CSE keeps it in a saved register for the inline's uses as well).
static inline void Rot0_18(MATRIX *r, Shape18 *o) {
    MatRotationSV_18(r, &o->m_08);
}

// The shape turned by its spin about its centre (func_80035904's case 0), r, d and rc the
// case's. Group D53: as an inline, &r and &rc are built again at each call and c and r.t kept in
// saved registers, as the original's (written in the case, CSE gives &r's uses one pseudo); r, d
// and rc passed in keep the original's frame and slots (as the inline's own, the frame is 8
// bytes smaller), n the inline's own. Group D74: the spin's rotation called first, from the
// case, and d's address passed again as dv (set in the case after that call, so it doesn't
// cross it): d's address in a saved register for the VecSubTo, as the original's.
static inline void Turn0_18(Shape18 *o, MATRIX *r, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    MATRIX n;
    Vector3 *c;
    Vector3 *t;

    c = &o->m_44;
    r->t[0] = r->t[1] = r->t[2] = 0;
    VecRotate(r, c, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, c, rc);
    VecCopyL18(t, d);
    MatMul(r, &o->m_60, &n);
    VecRotateGte((Vector3 *)o->m_60.t, (Vector3 *)n.t);
    VecAdd((Vector3 *)n.t, t);
    o->m_60 = n;
}

// The shape's spin as a matrix
static inline void SpinM18(MATRIX *d, Shape18 *o) {
    MATRIX r;

    MatRotationSV_18(&r, &o->m_08);
    r.t[0] = r.t[1] = r.t[2] = 0;
    *d = r;
}

// The shape's spin given a turn by q
static inline void Kick18(Shape18 *o, Quaternion *q, MATRIX *m) {
    QuatMatrix(q, m);
    o->m_08.vx *= 3;
    o->m_08.vy *= 3;
    o->m_08.vz *= 3;
    // The angles added in. Group D74b: the spin's x and y read through a (set after the call)
    // between the call and the angles' copy, z first after it: the original's loads, ahead of the
    // copy, and its stores after all three adds. Through an a += b inline taking &d, d's address
    // was that inline's argument copy, and CSE reused it for the pivot's d (the same slot), whose
    // saved register then was set here.
    {
        SVECTOR d;
        SVECTOR *a;
        int x, y, z;

        {
            SVECTOR w;

            MatAnglesXYZ(m, &w);
            a = &o->m_08;
            x = a->vx;
            y = a->vy;
            d = w;
        }
        z = a->vz;
        x += d.vx;
        y += d.vy;
        z += d.vz;
        a->vx = x;
        a->vy = y;
        a->vz = z;
    }
    o->m_08.vx = o->m_08.vx >> 2;
    o->m_08.vy = o->m_08.vy >> 2;
    o->m_08.vz = o->m_08.vz >> 2;
}

// The pivot's two halves (the default case's): r.t = c - (r c), returning &r.t; then the shape
// turned by r. Group D74: called in two blocks of the case, so d and n share a slot, with d's
// address passed again as dv and r.t's kept from the first to the second (both in saved
// registers, as the original's; through a macro neither is).
static inline Vector3 *PivA18(MATRIX *r, Vector3 *c, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    Vector3 *t;

    r->t[0] = r->t[1] = r->t[2] = 0;
    VecRotate(r, c, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, c, rc);
    VecCopyL18(t, d);
    return t;
}

static inline void PivB18(Shape18 *o, MATRIX *r, MATRIX *n, Vector3 *t) {
    MatMul(r, &o->m_60, n);
    VecRotateGte((Vector3 *)o->m_60.t, (Vector3 *)n->t);
    VecAdd((Vector3 *)n->t, t);
    o->m_60 = *n;
}

// The first half of the pivot about pts[0]'s contact point (cases 1 and 2, r.t already zeroed by
// SpinM18). Group D74b: the point's address written at each use, so it's read again from pts[0]
// each time, as the original's (a parameter of its own is kept in a register).
static inline Vector3 *PivS18(MATRIX *r, Pt18 **p, Vector3 *d, Vector3 *rc, Vector3 *dv) {
    Vector3 *t;

    VecRotate(r, &p[0]->m_10, rc);
    t = (Vector3 *)r->t;
    VecAdd(rc, t);
    VecSubTo(dv, &p[0]->m_10, rc);
    VecCopyL18(t, d);
    return t;
}

// One frame of the shape's flight against the ground its points touch
// Group X2: the kick's matrix and the friction vector passed through block-local pointers (131 ->
// 123 aligned).
// Group X3: both QuatFromAxis angles cast to short, as the original's sll/sra before each call
// (123 -> 121 aligned).
// Group D32 (121 -> 115 aligned): case 0's pivot through PivotU18. Left there: &r is kept (the
// inline's r) and &d and r.t built again, the original the other way round.
// Group D53 (115 -> 111 aligned, 914 instructions): case 0 through Turn0_18: its &r, &rc, c and
// r.t as the original's. Left there: &d is folded into VecSubTo's argument (the original keeps it
// in $s0).
// Group D74 (111 -> 72 aligned, 914 instructions): case 0's &d in $s0 (Rot0_18, dv); the default
// case's pivot through PivA18/PivB18; the product k * 2500 kept in k; the tail's four vector
// addresses through pointers set at its top and the translation's copies through &o->m_60 (all
// in saved registers, as the original's). Left: cases 1 and 2.
// Group D74b (72 -> 0 aligned, matched): cases 1 and 2's pivot through PivS18/PivB18 in two blocks
// (d's and rc's addresses set in the case: in saved registers, as the original's), case 2's kick
// through a block-local pointer to r (r's address kept from QuatMatrix to MatMul), the spin's sum
// as Kick18's comment says, and each angle's last steps in one expression (case 2's in the call's
// argument, case 1's divisor after the product's shift): their registers.
void func_80035904(Shape18 *o) {
    Pt18 *pts[20];
    Vector3 nrm;
    Vector3 vel;
    Vector3 *sp;
    int n, i;
    int dt = gTimerFrameMs;
    int vy;

    dt = (dt << 12) / 33;
    i = 0;
    n = 0;
    {
        Pt18 *p;
        Pt18 **q;

        if (i < o->m_04) {
            p = o->m_00;
            q = pts;
            do {
                if (p->m_00) {
                    *q++ = p;
                    n++;
                }
                i++;
                p++;
            } while (i < o->m_04);
        }
    }
    vel = o->m_50;
    if (vel.vy < 100) {
        vel.vy -= 200;
    }
    vy = o->m_50.vy;
    if (o->m_C1) {
        if (n >= 3) {
            o->m_C1 = 0;
        } else if (n == 1) {
            if ((pts[0]->m_30 & 1) == 0) {
                o->m_C1 = 0;
            }
        } else if (n == 2) {
            if ((pts[1]->m_30 & 1) == 0) {
                o->m_C1 = 0;
            }
            if ((pts[0]->m_30 & 1) == 0) {
                o->m_C1 = 0;
            }
        }
    }
    if (n == 0) {
        o->m_C2 = 0;
    } else {
        o->m_C2 = 1;
    }
    switch (n) {
    case 0: {
        MATRIX r;
        Vector3 d;
        Vector3 rc;

        Vector3 *dv;

        // dv set after the rotation's call: it takes $s0 ahead of c
        Rot0_18(&r, o);
        dv = &d;
        Turn0_18(o, &r, &d, &rc, dv);
    }
        sp = &o->m_50;
        break;
    case 2:
        VecCopyL18(&nrm, &pts[0]->m_1C);
        VecAdd(&nrm, &pts[1]->m_1C);
        VecNormalize(&nrm);
        sp = &o->m_50;
        if (VecDotFix(&nrm, sp) > 0) {
            pts[0]->m_00 = 0;
            pts[1]->m_00 = 0;
            break;
        }
        {
            Vector3 v, a, b, c0, c1, e;

            v = vel;
            VecNormalize(&v);
            a = pts[0]->m_10;
            VecSub(&a, &o->m_44);
            b = pts[1]->m_10;
            VecSub(&b, &o->m_44);
            VecCrossFix(&c0, &vel, &a);
            VecCrossFix(&c1, &vel, &b);
            e = pts[0]->m_10;
            VecSub(&e, &pts[1]->m_10);
            VecNormalize(&e);
            if (VecDotFix(&c0, &c1) < 0 || o->m_C1) {
                Vector3 f;
                Quaternion q;
                int k;

                VecCrossFix(&f, &e, &a);
                VecNormalize(&f);
                k = VecDotFix(&f, &vel) * 0x66 >> 12 << 12;
                QuatFromAxis(
                    &q, &e,
                    (short)(0x1000 -
                            ((k / ((pts[0]->m_28 + pts[1]->m_28) >> 1) << 12) / 12868 & 0xFFF)));
                {
                    MATRIX r;
                    Vector3 *t;

                    {
                        MATRIX *pr = &r;

                        Kick18(o, &q, pr);
                    }
                    SpinM18(&r, o);
                    {
                        Vector3 d, rc;

                        Vector3 *dw = &d;
                        Vector3 *pc = &rc;

                        t = PivS18(&r, pts, &d, pc, dw);
                    }
                    {
                        MATRIX n;

                        PivB18(o, &r, &n, t);
                    }
                }
                pts[0]->m_00 = 0;
                pts[1]->m_00 = 0;
                break;
            }
            if (VecDotFix(&vel, &e) > 0) {
                pts[1]->m_00 = 0;
            } else {
                pts[0]->m_00 = 0;
                pts[0] = pts[1];
            }
        }
    case 1: {
        Vector3 c, ax, t;
        Quaternion q;
        int k;

        VecCopyL18(&nrm, &pts[0]->m_1C);
        c = o->m_44;
        VecSub(&c, &pts[0]->m_10);
        VecCrossFix(&ax, &c, &vel);
        VecNormalize(&ax);
        VecCrossFix(&t, &ax, &c);
        VecNormalize(&t);
        sp = &o->m_50;
        k = VecDotFix(sp, &t) * 0x66 >> 12 << 12;
        k /= pts[0]->m_28;
        k = (k << 12) / 12868;
        if (k > 0x1000) {
            k = 0x1000;
        }
        QuatFromAxis(&q, &ax, (short)k);
        {
            MATRIX r;
            Vector3 *t;

            {
                MATRIX *pr = &r;

                Kick18(o, &q, pr);
            }
            SpinM18(&r, o);
            {
                Vector3 d, rc;

                Vector3 *dw = &d;

                t = PivS18(&r, pts, &d, &rc, dw);
            }
            {
                MATRIX n;

                PivB18(o, &r, &n, t);
            }
        }
        pts[0]->m_00 = 0;
        break;
    }
    default: {
        Vector3 f, c;
        int k;

        f.vx = 0;
        f.vy = 0;
        f.vz = 0;
        nrm.vx = 0;
        nrm.vy = 0;
        nrm.vz = 0;
        for (i = 0; i < n; i++) {
            VecAdd(&nrm, &pts[i]->m_1C);
        }
        VecDiv(&nrm, n);
        VecNormalize(&nrm);
        o->m_50.vy -= 0x4C8;
        for (i = 0; i < n; i++) {
            pts[i]->m_00 = 0;
        }
        sp = &o->m_50;
        {
            Vector3 *pf = &f;

            VecMulTo(pf, &nrm, VecDotFix(&nrm, sp));
        }
        VecShr(&f, 12);
        VecSub(sp, &f);
        k = 2500;
        k = (int)((u32)VecLength(&f) >> 12) * k;
        k /= 25;
        if (k > 2500) {
            k = 2500;
        }
        VecMul(&f, k);
        VecShr(&f, 12);
        if ((u32)VecLength(&f) > 1000) {
            VecSub(sp, &f);
            c.vx = 0;
            c.vy = 0;
            c.vz = 0;
            for (i = 0; i < n; i++) {
                VecAdd(&c, &pts[i]->m_10);
            }
            do {
                VecDiv(&c, n);
            } while (0);
            {
                MATRIX r;
                Vector3 *t;

                Rot0_18(&r, o);
                {
                    Vector3 d, rc;

                    Vector3 *dw = &d;

                    t = PivA18(&r, &c, &d, &rc, dw);
                }
                {
                    MATRIX n;

                    PivB18(o, &r, &n, t);
                }
            }
        }
        break;
    }
    }
    {
        Vector3 pos, d, c, b, a;
        // set first, each keeps a saved register of its own (pa $s2 to pd $s3, as the original's)
        MATRIX *m = &o->m_60;
        Vector3 *pd = &d;
        Vector3 *pc = &c;
        Vector3 *pb = &b;
        Vector3 *pa = &a;

        pos.vx = m->t[0];
        pos.vy = m->t[1];
        pos.vz = m->t[2];
        VecMulTo(pa, sp, 0x66);
        VecShrTo(pb, pa, 12);
        VecMulTo(pc, pb, dt);
        VecShrTo(pd, pc, 12);
        VecAdd(&pos, pd);
        if (n != 0 && o->m_06 != n) {
            o->m_C3 = 1;
        } else {
            o->m_C3 = 0;
        }
        if (o->m_C3) {
            o->m_16F = vy;
        }
        o->m_06 = n;
        o->m_50.vy -= dt * 0x4C8 >> 12;
        m->t[0] = pos.vx;
        m->t[1] = pos.vy;
        m->t[2] = pos.vz;
        VecSubTo(&d, &o->m_38, &pos);
        if ((u32)VecLength(&d) < 1000) {
            o->m_07 = 1;
        }
        VecCopyL18(&o->m_38, &pos);
        if (o->m_C2 || (u32)VecLength(sp) < 1000) {
            o->m_08.vx = o->m_08.vx * 0x36B >> 10;
            o->m_08.vy = o->m_08.vy * 0x36B >> 10;
            o->m_08.vz = o->m_08.vz * 0x36B >> 10;
            d = o->m_50;
            VecMul(&d, 0x1F0);
            VecShr(&d, 12);
            VecSub(sp, &d);
        }
    }
}

void func_8003674C(Shape18 *o) {
    Vector3 t;
    int i;

    for (i = 0; i < o->m_04; i++) {
        Pt18 *p = &o->m_00[i];

        VecRotate(&o->m_60, &p->m_04, &t);
        VecAdd(&t, (Vector3 *)o->m_60.t);
        VecCopyL18(&p->m_10, &t);
    }
    VecRotate(&o->m_60, &o->m_18, &t);
    VecAdd(&t, (Vector3 *)o->m_60.t);
    VecCopyL18(&o->m_44, &t);
}

static inline Chan18 *Chan18Of(Slot18 *a) {
    return &a->m_08->m_100;
}

void func_80036850(Own18 *o) {
    Slot18 *a = &o->m_154->m_328;
    Chan18 *c;

    Chan18Of(a)->m_36 &= ~0x1000;
    c = Chan18Of(a);
    if (!(c->m_36 & 0x1000)) {
        c->m_0C = c->m_04 ? c->m_04->m_10 : 0;
    }
    a->m_34 = 0;
    if (o->m_158->m_00) {
        Vector3 v = o->m_154->m_30->m_64;

        CollPosMove(o->m_158, &v);
        o->m_154->m_30->m_64.vy = CollFaceHeight(o->m_158->m_00, &v, 0);
    }
    o->m_16F[0] = 0;
    o->m_16F[1] = 0;
    o->m_16F[2] = 0;
    o->m_16F[3] = 0;
    o->m_16F[4] = 0;
}

#ifdef NON_MATCHING
// 588 off (the same length, 605 to the original's 609 instructions):
// registers rotated almost everywhere ($s5 holds the shape where the
// original has $s6) and two spill slots fewer. The frame is the original's:
// the first step is an inline function, so its frame is one 32-byte slot
// the turn's product reuses; the bike's four vectors' scratch vectors (0x80
// to 0xB0) are freed for Aim18's frame while the aim matrix, after them at
// 0xB0, stays. Only declaring the matrix in the scratch vectors' block and
// using it through a pointer after it gave that (pm: not the original's
// form). The original also keeps a second copy of &o->m_D4 on the stack
// (0xDC, for the else branch), sp+0x30 from the turn to the first vector
// sum, and the abs tests are the branchless macro.
// Group 2n: the two packed vectors' fields read into locals first (x, y, z, then each times 4):
// the original extracts all three before it scales them, 172 to 156 aligned.
// Group 2o: VecDivTo declared void here (only this function's C calls it), 154.
extern "C" {
extern s8 D_800C75FC[];
extern s8 D_800C7601[];
void func_80036964(Shape18 *o);
}

static inline void VecFromS18(Vector3 *d, SVECTOR *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void Apply18(Vector3 *out, MATRIX *m, Vector3 *v) {
    VecRotate(m, v, out);
    VecAdd(out, (Vector3 *)m->t);
}

static inline void Rot18(MATRIX *m, SVECTOR *v) {
    MatRotation(m, v->vx, v->vy, v->vz);
}

// Each store through a pointer of its own: CSE folds only a pointer's offset-0 access to the
// address it knows (sp+0xC4..), so the stores are 0xC4($sp).. and &m keeps fewer references,
// taking $s2 after the aim's f, as the original's (group D78)
static inline void ZeroT18(MATRIX *m) {
    long *t = m->t;

    *t = 0;
    t = &m->t[1];
    *t = 0;
    t = &m->t[2];
    *t = 0;
}

// The flight frame's rotation through an inline: &m is passed fresh, as the original's, and not
// merged with the aim's &a at the same slot (group D61)
static inline void RotSV18(MATRIX *m, SVECTOR *a) {
    MatRotationSV_18(m, a);
}

// The product's translation turned and moved by the shape's: nt and m_80.t passed fresh, as the
// original's; mt (o->m_114.t) the caller's, kept in a spill slot (group D61)
static inline void TAddO18(Vector3 *nt, Vector3 *mt, Shape18 *o) {
    VecRotateGte(mt, nt);
    VecAdd(nt, (Vector3 *)o->m_80.t);
}

// The fall's step; &o->m_E8 taken at the add, where the original computes it (and spills it).
// Group D74: b's address set through *pb, the caller's pointer (as a pointer of the inline's own,
// integrate puts the constant address in at each use), so it is one pseudo in $s3 for both
// calls, kept for the aim's e (the same slot; the caller sets it again to &e).
static inline void Fall18(Shape18 *o, Vector3 *sp, Vector3 **pb) {
    Vector3 a, b;

    *pb = &b;
    VecMulTo(*pb, sp, 0xCC);
    VecShrTo(&a, *pb, 12);
    VecAdd(&o->m_E8, &a);
}

// m's translation set to v. Group D74: through the matrix's address, so the stores are 0x14($s4)..
// off &o->m_114 (kept for the aim's Apply18), as the original's; VecCopyL18 into m_114.t keeps
// that address apart (a spilled pointer, reloaded for the copy).
static inline void SetT18(MATRIX *m, Vector3 *v) {
    int x = v->vx, y = v->vy, z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void Aim18(Shape18 *o, Vector3 *pos, Vector3 *e, Vector3 *a, SVECTOR *u, Vector3 *b,
                         Vector3 *c, Vector3 *d, Rig18 *r, MATRIX *m, Vector3 *pe) {
    SVECTOR w;
    Vector3 f, g;

    {
        Pack18 p = r->m_04->m_08;
        int x = p.x, y = p.y, z = p.z;

        u->vx = x * 4;
        u->vy = y * 4;
        u->vz = z * 4;
    }
    {
        Pack18 p = r->m_04->m_0C;
        int x = p.x, y = p.y, z = p.z;

        w.vx = x * 4;
        w.vy = y * 4;
        w.vz = z * 4;
    }
    Rot18(m, u);
    ZeroT18(m);
    Vector3 *pf = &f;
    VecAddTo(pf, b, d);
    VecCopyL18(e, pf);
    f = *e;
    Vector3 *pg = &g;
    VecAddTo(pg, a, c);
    VecCopyL18(e, pg);
    Apply18(pg, m, e);
    VecAdd(pg, pf);
    SetT18(&o->m_114, pe);
    Apply18(pos, &o->m_114, &g);
}

// |v| < k, branchless. A workaround: the field and the test pinned to $v1 and $a0, the original's
// (the sign then takes $v0, and m_168's pointer, live across, $a1) (group D78)
#define ABSLT18(v, k) \
    ({ \
        register int x_ asm("$3") = (v); \
        int s_ = x_ >> 31; \
        register int c_ asm("$4"); \
        x_ ^= s_; \
        x_ -= s_; \
        c_ = x_ < (k); \
        c_; \
    })

// One frame of the shape's flight: moved by its speed, turned, and landed
void VecShlToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShlTo");
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");
// Group X2: VecDivTo called as void and the damped speed passed through a block-local pointer (156
// -> 151 aligned). Group D23 (143 aligned, the frame now the original's 0x108): the aim's two
// sums (Aim18's f and g) and the caller's e through pointer locals, which the original keeps in
// $s1, $s0 and $s3, and the angle's rotation without its do { } while (0). That spills four values
// as the original does, at 0xD0-0xDC, but not the same ones: the original keeps &o->m_114 in $s4
// and spills &a (sp+0x30, set after the matrix copy) and sp's copy; ours keeps &a in $s4 from the
// rotation's call and spills &o->m_114. The original's $s3 is sp+0x20 from the fall's first call
// on (Fall18's b, the same slot as e); as an inline that address is built at each call.
// Group D34 (143 -> 134 aligned): the rotation matrix's translation zeroed as one chained
// assignment (the original stores t[2], t[1], t[0]), and Fall18 taking o, so &o->m_E8 is made at
// the add, after VecShrTo, and the m_D4.vy store goes in VecMulTo's delay slot. Fall18 taking b
// from the caller keeps sp+0x20 in $s3 from the first call, as the original's, but needs the
// caller's e at function scope, which moves the frame (214).
// Group D61 (134 -> 104 aligned, 610 built): the rotation and the translation's turn through
// inlines (RotSV18, TAddO18), and the turn's b declared before a. Left: sp+0x20 in $s3 from the
// fall's first call, the else branch's spilled copy of sp, and the aim's registers.
// Group D63 (104 -> 99 aligned): the landing's test as two empty arms and an else.
// Group D74 (99 -> 67 aligned, 609 built): sp+0x20 through p20 from the fall to the aim, and
// m_114's translation set through SetT18. Left: the else branch's spilled copy of sp (CSE follows
// the jumps to the else and replaces sp2 by sp; the original's is stored at 0x78 and loaded at
// each of its four calls), which moves the fall's first set out of the first branch's delay slot.
// Group D77 (67 -> 58 aligned): &e passed to Aim18 as a constant, m_148 through one pointer pn,
// and the turn's copy into &o->m_D4.
// Group D78 (58 -> 12 aligned, 608 built): m.t zeroed through offset-0 pointers, the -1 and the abs
// tests pinned, b read by name past VecDivTo. Left: the else branch's spilled copy of sp (the one
// missing instruction), hit = 1's place in the else arm and l - 10's.
void func_80036964(Shape18 *o) {
    Vector3 *sp = &o->m_D4;
    Vector3 *sp2 = sp;
    Vector3 *p20;
    Vector3 *pn;
    int hit;

    o->m_171 = 0;
    o->m_172 = o->m_173;
    VecCopyL18(&o->m_C8, sp);
    o->m_E0 = o->m_E4;
    if (o->m_154->m_189 < -2) {
        o->m_D4.vx = 0;
        o->m_D4.vz = 0;
    }
    o->m_D4.vy -= 0x7F8;
    Fall18(o, sp, &p20);
    {
        MATRIX n, m;

        RotSV18(&m, &o->m_10);
        m.t[0] = m.t[1] = m.t[2] = 0;
        o->m_114 = m;
        MatMul(&o->m_80, &o->m_114, &n);
        TAddO18((Vector3 *)n.t, (Vector3 *)o->m_114.t, o);
        o->m_114 = n;
    }
    {
        int k = 0xC00;

        o->m_10.vx = o->m_10.vx * k >> 12;
        o->m_10.vz = o->m_10.vz * k >> 12;
    }
    Vector3 pos;
    {
        Vector3 e;
        Vector3 a;
        SVECTOR u;
        MATRIX *pm;
        Vector3 c, b, d;
        Bike18 *bk = o->m_154;
        int k = 12 - bk->m_328.m_04->m_1C;
        Rig18 *r = &bk->m_370;
        if (1) {
            Vector3 t, v, w;

            VecFromS18(&v, &r->m_10->m_18);
            VecShlToV(&t, &v, k);
            VecCopyL18(&a, &t);
            VecFromS18(&w, &r->m_10->m_10);
            VecShlToV(&t, &w, k);
            VecCopyL18(&b, &t);
            VecShlToV(&t, o->m_154->m_328.m_08->m_1BC, k);
            VecCopyL18(&c, &t);
            VecShlToV(&t, o->m_154->m_328.m_08->m_13C, k);
            VecCopyL18(&d, &t);
            MATRIX m;
            pm = &m;
        }
        hit = 0;
        // &e as a constant, so the inline's field stores fold to 0x24($sp).., while CSE gives its
        // calls p20's $s3, still holding sp+0x20 from the fall (groups D74, D77)
        Aim18(o, &pos, &e, &a, &u, &b, &c, &d, r, pm, &o->m_E8);
    }
    Vector3 last = pos;
    VecCopyL18(&o->m_15C, &pos);
    {
        int r = CollPosMove(&o->m_134, &pos);
        // One pointer for &o->m_148 from here to the hit block, set before the test (the original's
        // is in the bne's delay slot, common to both arms) (group D77)
        pn = &o->m_148;

        // A workaround: the -1 pinned to $v1, so r keeps CollPosMove's $v0 into the else, as the
        // original's (local alloc gave the -1 $v0 first, and r a copy in $a0) (group D78)
        register int m1 asm("$3") = -1;

        if (r == m1) {
            int h = CollFaceHeight(o->m_134.m_00, &pos, pn) + 0x333;

            VecShr(pn, 12);
            if (pos.vy < h) {
                pos.vy = h;
                hit = 2;
            }
        } else {
            hit = 1;
            do {
                func_80096E28((char *)o->m_134.m_00 + (r * 4 + 0x1C), pn, 14);
            } while (0);
        }
    }
    if (hit) {
        Vector3 d, n, e;
        int l;

        d = last;
        VecSub(&d, &pos);
        l = VecDotFix(&d, pn) - 10;
        n = o->m_148;
        VecMul(&n, l >> 2);
        VecShr(&n, 14);
        VecSub(&d, &n);
        if (hit == 1) {
            VecSub(&d, &n);
        }
        VecAdd(&pos, &d);
        VecSubTo(&e, &pos, &last);
        VecAdd(&o->m_E8, &e);
        l = VecDotFix(sp, pn);
        // Field by field through pn: the first load folds to 0x148($s6), the others stay 0x4($s1).., as
        // the original's (group D77)
        // The first load off o, the others through pn, as the original's (0x148($s6), 0x4($s1)..)
        {
            int x = o->m_148.vx, y = pn->vy, z = pn->vz;

            n.vx = x;
            n.vy = y;
            n.vz = z;
        }
        VecMul(&n, l >> 2);
        VecShr(&n, 14);
        if ((u8)(o->m_16C - 4) < 2) {
            int u;

            e.vx = o->m_D4.vx;
            e.vy = 0;
            e.vz = o->m_D4.vz;
            u = (u32)VecLength(&e) >> 12;
            if (u >= 2) {
                if (hit != 2) {
                    goto turn;
                }
                o->m_10.vy += (u << 12) / 360;
            }
            if (hit == 2) {
                VecShr(&n, 1);
            }
        turn:
            VecSub(sp, &n);
            {
                // b first: the original's b at 0x60 and a at 0x70 (group D61)
                Vector3 b, a;

                // b's address set before VecMulTo (its 0xF33 then comes before the call, its set
                // in the call's delay slot), kept live past VecDivTo in $s0 by a KEEP_LIVE, while
                // the copy reads b itself: 0x60($sp)..0x68($sp), as the original's (group D78)
                Vector3 *pb = &b;

                VecMulTo(&a, sp, 0xF33);

                VecDivToV(pb, &a, 0x1000);
                KEEP_LIVE(pb);
                VecCopyL18(&o->m_D4, &b);
            }
            if (hit == 1 && o->m_168 && !ABSLT18(o->m_D4.vx, 3001) && !ABSLT18(o->m_D4.vz, 3001) &&
                *o->m_168 != -1 && o->m_154->m_189 == -2) {
                o->m_16D = hit;
                o->m_168 = D_800C7601 + o->m_16C * 10;
            }
            if (o->m_168 && ABSLT18(o->m_D4.vx, 1000) && ABSLT18(o->m_D4.vz, 1000) &&
                *o->m_168 != -1) {
                o->m_16D = 1;
            }
        } else {
            VecSub(sp2, &n);
            VecShrTo(&e, &n, 1);
            VecSub(sp2, &e);
            VecMul(sp2, 0xDAC);
            VecShr(sp2, 12);
        }
        if (o->m_154->m_189 >= 0) {
            int c = o->m_16C;

            // Two empty arms, then the landing: the 2 is kept in $a1 for both its tests and
            // c == 2's arm comes first, as the original's (group D63)
            if (c == 2 && hit == 1) {
            } else if ((u8)(o->m_16C - 4) < 2 && hit == 1) {
            } else {
                if (hit == 2) {
                    o->m_168 = D_800C75FC + c * 10;
                } else {
                    o->m_168 = D_800C7601 + c * 10;
                }
                o->m_154->m_189 = -1;
            }
        }
        if (!o->m_172) {
            o->m_171 = 1;
            o->m_170++;
        }
        if (o->m_173 < 0xFF) {
            o->m_173++;
        }
    } else {
        o->m_173 = 0;
        o->m_D4.vx *= 0xFD2;
        o->m_D4.vz *= 0xFD2;
        o->m_D4.vx >>= 12;
        o->m_D4.vz >>= 12;
    }
    o->m_E4 = VecLength(sp);
    SetT18(&o->m_114, &o->m_E8);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_18", func_80036964);
#endif

void MatRotationSV_18(void *a, SVECTOR *v) {
    MatRotation(a, v->vx, v->vy, v->vz);
}

void ControlListStep(WidgetControl *o, ScenePage *s, int dir, Widget *it) {
    int wrapped = 0;
    int back = 0;

    if (dir) {
        SceneList *p = PageFindList(s, o->m_0C);

        if (p) {
            if (o->m_own) {
                o->m_index = it->m_04[0];
            } else if (dir > 0) {
                int last;

                o->m_index++;
                o->m_scroll++;
                switch (o->m_listWrap) {
                case 0:
                    if (o->m_scroll >= p->m_n.m_count) {
                        o->m_scroll = 0;
                    }
                    break;
                case 1:
                case 2:
                    if (p->m_n.m_count < o->m_scroll) {
                        o->m_scroll = p->m_n.m_count;
                    }
                    break;
                }
                if (o->m_31) {
                    int d = o->m_prevIndex;

                    if (d != -1 && o->m_32) {
                        o->m_index = d;
                    }
                }
                o->m_32 = 0;
                last = p->m_n.m_count - 1;
                if (last < o->m_index) {
                    if (o->m_listWrap) {
                        if (o->m_listWrap > 0) {
                            switch (o->m_listWrap) {
                            case 1:
                                o->m_index = last;
                                wrapped = 1;
                                break;
                            case 2:
                                o->m_index = last;
                                break;
                            }
                        }
                    } else {
                        o->m_index = 0;
                    }
                }
            } else if (dir < 0) {
                o->m_index--;
                o->m_scroll--;
                if (o->m_scroll < 0) {
                    switch (o->m_listWrap) {
                    case 0:
                        o->m_scroll = p->m_n.m_count - 1;
                        break;
                    case 1:
                    case 2:
                        o->m_scroll = 0;
                        break;
                    }
                }
                if (o->m_31) {
                    int d = o->m_prevIndex;

                    back = 1;
                    if (d != -1 && !o->m_32) {
                        o->m_index = d;
                    }
                }
                o->m_32 = 1;
                if (o->m_index < 0) {
                    switch (o->m_listWrap) {
                    case -1: // an empty case for the compare tree: 0 first, then 1 and 2
                        break;
                    case 0:
                        o->m_index = p->m_n.m_count - 1;
                        break;
                    case 1:
                        o->m_index = 0;
                        wrapped = 1;
                        break;
                    case 2:
                        o->m_index = 0;
                        break;
                    }
                }
            }
            if (!wrapped) {
                PageEvent *e = PageFindEventSeq(s, (char *)p->m_data + o->m_index * 32);
                int f;

                if (!back) {
                    f = e->m_back;
                } else {
                    f = !e->m_back;
                }
                if (e) {
                    SeqStart(e->m_seq, e->m_cont, f, -1);
                }
            }
        }
    }
    o->m_prevIndex = o->m_index;
}
