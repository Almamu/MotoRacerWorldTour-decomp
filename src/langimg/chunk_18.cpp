#include "common.h"
#include "psyq.h"

/* The game's code built with GCC 2.91.66 (docs/matching/issue-19-langimg-chunk18.md). */

extern "C" {
struct Vec18 {
    int x, y, z;
};
struct Sound18 {
    void *m_00;
};
// A point of a shape (0x54 bytes)
struct Pt18 {
    int m_00;
    Vec18 m_04; // in the shape
    Vec18 m_10; // placed
    Vec18 m_1C;
    int m_28;
    u8 m_2C[4];
    int m_30;
    struct Sound18 m_34; // its ground
    u8 m_38[0x10];
    Vec18 m_48; // the ground's normal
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
    Vec18 m_18;
    u8 m_24[0x14];
    Vec18 m_38; // last frame's position
    Vec18 m_44; // its centre
    Vec18 m_50; // its speed
    u8 m_5C[4];
    MATRIX m_60;
    MATRIX m_80;
    u8 m_A0[0x21];
    s8 m_C1;
    s8 m_C2; // touching
    s8 m_C3; // touching more points than last frame
    u8 m_C4[4];
    Vec18 m_C8;
    Vec18 m_D4; // its speed
    int m_E0;
    int m_E4;
    Vec18 m_E8;
    MATRIX m_F4;
    MATRIX m_114;
    Sound18 m_134;
    u8 m_138[0x10];
    Vec18 m_148; // the ground's normal
    struct Bike18 *m_154;
    Sound18 *m_158;
    Vec18 m_15C;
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
    Vec18 *m_13C;
    u8 m_140[0x7C];
    Vec18 *m_1BC;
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
    Vec18 m_64;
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

void func_80098768(MATRIX *m, Vec18 *v, Vec18 *out);
Vec18 *func_800997D0(Vec18 *v, Vec18 *a);
void func_80097E4C(void *a, int x, int y, int z);
int func_8001B350(Sound18 *s, Vec18 *v);
int func_8001AFF4(void *s, Vec18 *v, Vec18 *n);
void func_80096E28(void *e, Vec18 *out, int shift);
Vec18 *func_80099D48(Vec18 *v, int shift);
Vec18 *func_800998D0(Vec18 *out, Vec18 *a, Vec18 *b);
int func_8009923C(Vec18 *v);
Vec18 *func_80099DCC(Vec18 *d, Vec18 *s, int k);
int func_80099B88(Vec18 *a, Vec18 *b);
Vec18 *func_8009964C(Vec18 *v, int k);
Vec18 *func_80099834(Vec18 *v, Vec18 *a);
void func_80035518(Shape18 *o);

// A menu's page: its entries
struct Row18 {
    u8 m_00[0x20];
};
struct Page18 {
    u8 m_00[0x24];
    int m_24 : 24; // how many entries
    Row18 *m_28;
};
struct Ent18 {
    u8 m_00[0x28];
    int m_28;
    void *m_2C;
    void *m_30;
};
// A cursor on a menu
struct Menu18 {
    u8 m_00[0xC];
    u8 m_0C[0x20];
    s8 m_2C; // the entry
    s8 m_2D; // last frame's
    s8 m_2E;
    s8 m_2F; // the wrap mode: 0 around, 1 stop and signal, 2 stop
    s8 m_30;
    s8 m_31;
    s8 m_32;
};
struct Item18 {
    u8 m_00[4];
    u8 m_04;
};
Page18 *func_8003AA90(void *s, void *name);
Ent18 *func_8003B3C4(void *s, Row18 *r);
int func_80019578(void *s, void *a, int back, int c);
void func_80037318(Menu18 *o, void *s, int dir, Item18 *it);

void func_8003674C(Shape18 *o);
void func_80036850(Own18 *o);
void func_800372E8(void *a, SVECTOR *v);
}

static inline void VecCopyL18(Vec18 *d, Vec18 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

static inline int Abs18(int x) {
    return x < 0 ? -x : x;
}

static inline int Max18(int m, int v) {
    int av = Abs18(v);
    int am = Abs18(m);

    return av > am ? v : m;
}

#ifdef NON_MATCHING
// 18 off, registers only: in the max-abs helper the result (the old
// maximum) is in $a1 and the new value in $a0, the original the other way
// round. Its forms tried: ?:, if/else, a result local, the arguments
// swapped, a pointer, the abs values in locals in both orders (this one
// fixed the others), the comparison turned round. The matrix is reached
// through a pointer (its translation at 0x14), the outer loop is a
// do-while (with the goto form the saved registers rotated) and the hit
// flag is set after its call.
void func_80035518(Shape18 *o) {
    MATRIX *m = &o->m_60;
    Vec18 pos, acc, a, b, c, d;
    int moved, iter;
    Pt18 *p;
    int i;

    {
        int x = m->t[0];
        int y = m->t[1];
        int z = m->t[2];

        iter = 0;
        pos.x = x;
        pos.y = y;
        pos.z = z;
    }
    do {
        p = o->m_00;
        moved = 0;
        acc.x = 0;
        acc.y = 0;
        acc.z = 0;
        for (i = 0; i < o->m_04; i++, p++) {
            int k, hit;

            k = 0;
            do {
                int r;

                hit = 0;
                {
                    int x = p->m_10.x;
                    int y = p->m_10.y;
                    int z = p->m_10.z;

                    a.x = x;
                    a.y = y;
                    a.z = z;
                    b.x = x;
                    b.y = y;
                    b.z = z;
                }
                r = func_8001B350(&p->m_34, &a);
                if (r == -1) {
                    int h = func_8001AFF4(p->m_34.m_00, &a, &p->m_48);

                    func_80099D48(&p->m_48, 12);
                    if (a.y < h) {
                        hit = 2;
                        a.y = h;
                    }
                } else {
                    func_80096E28((char *)p->m_34.m_00 + (r * 4 + 0x1C), &p->m_48, 14);
                    hit = 1;
                }
                func_800998D0(&c, &b, &a);
                k++;
            } while (0x19000 < func_8009923C(&c) && k < 50);
            if (hit) {
                int l;

                func_80099DCC(&c, &p->m_48, 2);
                VecCopyL18(&p->m_1C, &c);
                func_800998D0(&c, &b, &a);
                l = func_80099B88(&c, &p->m_1C) - 10;
                d = p->m_1C;
                func_8009964C(&d, l + (l >> 3));
                func_80099D48(&d, 12);
                func_80099834(&c, &d);
                func_800997D0(&a, &c);
                p->m_00 = 1;
                func_80099834(&a, &b);
                acc.x = Max18(acc.x, a.x);
                acc.y = Max18(acc.y, a.y);
                acc.z = Max18(acc.z, a.z);
                moved++;
            }
        }
        iter++;
        p = o->m_00;
        for (i = 0; i < o->m_04; i++, p++) {
            func_800997D0(&p->m_10, &acc);
        }
        func_800997D0(&pos, &acc);
    } while (moved && iter < 3);
    {
        Vec18 *s = &pos;
        int x = s->x;
        int y = s->y;
        int z = s->z;

        m->t[0] = x;
        m->t[1] = y;
        m->t[2] = z;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_18", func_80035518);
#endif

#ifdef NON_MATCHING
extern "C" {
extern int D_800D6100; // the frame's time
struct Quat18 {
    s16 v[4];
};
MATRIX *func_80098674(MATRIX *a, MATRIX *b, MATRIX *out);
void func_8009887C(long *in, long *out);
Vec18 *func_80099718(Vec18 *out, Vec18 *v, int k);
void func_80098E9C(Vec18 *v);
Vec18 *func_80099690(Vec18 *v, int k);
Vec18 *func_80099908(Vec18 *d, Vec18 *a, Vec18 *b);
Quat18 *func_80098968(Quat18 *d, Vec18 *v, s16 a);
void func_80098BD8(Quat18 *q, MATRIX *m);
SVECTOR *func_800984A0(MATRIX *m, SVECTOR *r);
u32 func_8009923C_u(Vec18 *v) asm("func_8009923C");
void func_80035904(Shape18 *o);
}

static inline void SAdd18(SVECTOR *a, SVECTOR *b) {
    int x = a->vx + b->vx;
    int y = a->vy + b->vy;
    int z = a->vz + b->vz;

    a->vx = x;
    a->vy = y;
    a->vz = z;
}

static inline Vec18 *Apply18v(Vec18 *out, MATRIX *m, Vec18 *v) {
    func_80098768(m, v, out);
    return out;
}

static inline Vec18 *ApplyR18(Vec18 *out, MATRIX *m, Vec18 *v) {
    func_800997D0(Apply18v(out, m, v), (Vec18 *)m->t);
    return out;
}

// The shape turned by r about c (a macro: its blocks' locals are freed
// and reused as the original's)
#define PIVOT18(o, r, c)                                                                                           \
    {                                                                                                              \
        Vec18 d, rc;                                                                                               \
                                                                                                                   \
        func_800998D0(&d, c, ApplyR18(&rc, &r, c));                                                                \
        VecCopyL18((Vec18 *)r.t, &d);                                                                              \
    }                                                                                                              \
    {                                                                                                              \
        MATRIX n;                                                                                                  \
                                                                                                                   \
        func_80098674(&r, &o->m_60, &n);                                                                           \
        func_8009887C(o->m_60.t, n.t);                                                                             \
        func_800997D0((Vec18 *)n.t, (Vec18 *)r.t);                                                                 \
        o->m_60 = n;                                                                                               \
    }

// The shape's spin as a matrix
static inline void SpinM18(MATRIX *d, Shape18 *o) {
    MATRIX r;

    func_800372E8(&r, &o->m_08);
    r.t[0] = r.t[1] = r.t[2] = 0;
    *d = r;
}

// The angles of a turn
static inline SVECTOR Angles18(MATRIX *m) {
    SVECTOR w;

    func_800984A0(m, &w);
    return w;
}

// The shape's spin given a turn by q
static inline void Kick18(Shape18 *o, Quat18 *q, MATRIX *m) {
    func_80098BD8(q, m);
    o->m_08.vx *= 3;
    o->m_08.vy *= 3;
    o->m_08.vz *= 3;
    {
        SVECTOR d = Angles18(m);

        SAdd18(&o->m_08, &d);
    }
    o->m_08.vx = o->m_08.vx >> 2;
    o->m_08.vy = o->m_08.vy >> 2;
    o->m_08.vz = o->m_08.vz >> 2;
}

// One frame of the shape's flight against the ground its points touch
void func_80035904(Shape18 *o) {
    Pt18 *pts[20];
    Vec18 nrm;
    Vec18 vel;
    Vec18 *sp;
    int n, i;
    int dt = D_800D6100;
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
    if (vel.y < 100) {
        vel.y -= 200;
    }
    vy = o->m_50.y;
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
        Vec18 d, rc;
        MATRIX n;

        func_800372E8(&r, &o->m_08);
        r.t[0] = r.t[1] = r.t[2] = 0;
        func_800998D0(&d, &o->m_44, ApplyR18(&rc, &r, &o->m_44));
        VecCopyL18((Vec18 *)r.t, &d);
        func_80098674(&r, &o->m_60, &n);
        func_8009887C(o->m_60.t, n.t);
        func_800997D0((Vec18 *)n.t, (Vec18 *)r.t);
        o->m_60 = n;
    }
        sp = &o->m_50;
        break;
    case 2:
        VecCopyL18(&nrm, &pts[0]->m_1C);
        func_800997D0(&nrm, &pts[1]->m_1C);
        func_80098E9C(&nrm);
        sp = &o->m_50;
        if (func_80099B88(&nrm, sp) > 0) {
            pts[0]->m_00 = 0;
            pts[1]->m_00 = 0;
            break;
        }
        {
            Vec18 v, a, b, c0, c1, e;

            v = vel;
            func_80098E9C(&v);
            a = pts[0]->m_10;
            func_80099834(&a, &o->m_44);
            b = pts[1]->m_10;
            func_80099834(&b, &o->m_44);
            func_80099908(&c0, &vel, &a);
            func_80099908(&c1, &vel, &b);
            e = pts[0]->m_10;
            func_80099834(&e, &pts[1]->m_10);
            func_80098E9C(&e);
            if (func_80099B88(&c0, &c1) < 0 || o->m_C1) {
                Vec18 f;
                Quat18 q;
                int k;

                func_80099908(&f, &e, &a);
                func_80098E9C(&f);
                k = func_80099B88(&f, &vel) * 0x66 >> 12 << 12;
                k = (k / ((pts[0]->m_28 + pts[1]->m_28) >> 1) << 12) / 12868;
                func_80098968(&q, &e, 0x1000 - (k & 0xFFF));
                {
                    MATRIX r;

                    Kick18(o, &q, &r);
                    SpinM18(&r, o);
                    PIVOT18(o, r, &pts[0]->m_10);
                }
                pts[0]->m_00 = 0;
                pts[1]->m_00 = 0;
                break;
            }
            if (func_80099B88(&vel, &e) > 0) {
                pts[1]->m_00 = 0;
            } else {
                pts[0]->m_00 = 0;
                pts[0] = pts[1];
            }
        }
    case 1: {
        Vec18 c, ax, t;
        Quat18 q;
        int k;

        VecCopyL18(&nrm, &pts[0]->m_1C);
        c = o->m_44;
        func_80099834(&c, &pts[0]->m_10);
        func_80099908(&ax, &c, &vel);
        func_80098E9C(&ax);
        func_80099908(&t, &ax, &c);
        func_80098E9C(&t);
        sp = &o->m_50;
        k = func_80099B88(sp, &t) * 0x66 >> 12 << 12;
        k = (k / pts[0]->m_28 << 12) / 12868;
        if (k > 0x1000) {
            k = 0x1000;
        }
        func_80098968(&q, &ax, k);
        {
            MATRIX r;

            Kick18(o, &q, &r);
            SpinM18(&r, o);
            PIVOT18(o, r, &pts[0]->m_10);
        }
        pts[0]->m_00 = 0;
        break;
    }
    default: {
        Vec18 f, c;
        int k;

        f.x = 0;
        f.y = 0;
        f.z = 0;
        nrm.x = 0;
        nrm.y = 0;
        nrm.z = 0;
        for (i = 0; i < n; i++) {
            func_800997D0(&nrm, &pts[i]->m_1C);
        }
        func_80099690(&nrm, n);
        func_80098E9C(&nrm);
        o->m_50.y -= 0x4C8;
        for (i = 0; i < n; i++) {
            pts[i]->m_00 = 0;
        }
        sp = &o->m_50;
        func_80099718(&f, &nrm, func_80099B88(&nrm, sp));
        func_80099D48(&f, 12);
        func_80099834(sp, &f);
        k = 2500;
        k = (int)(func_8009923C_u(&f) >> 12) * k / 25;
        if (k > 2500) {
            k = 2500;
        }
        func_8009964C(&f, k);
        func_80099D48(&f, 12);
        if (func_8009923C_u(&f) > 1000) {
            func_80099834(sp, &f);
            c.x = 0;
            c.y = 0;
            c.z = 0;
            for (i = 0; i < n; i++) {
                func_800997D0(&c, &pts[i]->m_10);
            }
            func_80099690(&c, n);
            {
                MATRIX r;

                func_800372E8(&r, &o->m_08);
                r.t[0] = r.t[1] = r.t[2] = 0;
                PIVOT18(o, r, &c);
            }
        }
        break;
    }
    }
    {
        Vec18 pos, d, c, b, a;

        VecCopyL18(&pos, (Vec18 *)o->m_60.t);
        func_80099718(&a, sp, 0x66);
        func_80099DCC(&b, &a, 12);
        func_80099718(&c, &b, dt);
        func_80099DCC(&d, &c, 12);
        func_800997D0(&pos, &d);
        if (n != 0 && o->m_06 != n) {
            o->m_C3 = 1;
        } else {
            o->m_C3 = 0;
        }
        if (o->m_C3) {
            o->m_16F = vy;
        }
        o->m_06 = n;
        o->m_50.y -= dt * 0x4C8 >> 12;
        VecCopyL18((Vec18 *)o->m_60.t, &pos);
        func_800998D0(&d, &o->m_38, &pos);
        if (func_8009923C_u(&d) < 1000) {
            o->m_07 = 1;
        }
        VecCopyL18(&o->m_38, &pos);
        if (o->m_C2 || func_8009923C_u(sp) < 1000) {
            o->m_08.vx = o->m_08.vx * 0x36B >> 10;
            o->m_08.vy = o->m_08.vy * 0x36B >> 10;
            o->m_08.vz = o->m_08.vz * 0x36B >> 10;
            d = o->m_50;
            func_8009964C(&d, 0x1F0);
            func_80099D48(&d, 12);
            func_80099834(sp, &d);
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_18", func_80035904);
#endif

void func_8003674C(Shape18 *o) {
    Vec18 t;
    int i;

    for (i = 0; i < o->m_04; i++) {
        Pt18 *p = &o->m_00[i];

        func_80098768(&o->m_60, &p->m_04, &t);
        func_800997D0(&t, (Vec18 *)o->m_60.t);
        VecCopyL18(&p->m_10, &t);
    }
    func_80098768(&o->m_60, &o->m_18, &t);
    func_800997D0(&t, (Vec18 *)o->m_60.t);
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
        Vec18 v = o->m_154->m_30->m_64;

        func_8001B350(o->m_158, &v);
        o->m_154->m_30->m_64.y = func_8001AFF4(o->m_158->m_00, &v, 0);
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
extern "C" {
extern s8 D_800C75FC[];
extern s8 D_800C7601[];
Vec18 *func_80099718(Vec18 *out, Vec18 *v, int k);
Vec18 *func_8009975C(Vec18 *out, Vec18 *v, int k);
Vec18 *func_80099898(Vec18 *out, Vec18 *a, Vec18 *b);
MATRIX *func_80098674(MATRIX *a, MATRIX *b, MATRIX *out);
void func_8009887C(long *in, long *out);
Vec18 *func_80099DA0(Vec18 *d, Vec18 *s, int k);
void func_80036964(Shape18 *o);
}

static inline void VecFromS18(Vec18 *d, SVECTOR *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->x = x;
    d->y = y;
    d->z = z;
}

static inline void Apply18(Vec18 *out, MATRIX *m, Vec18 *v) {
    func_80098768(m, v, out);
    func_800997D0(out, (Vec18 *)m->t);
}

static inline void Rot18(MATRIX *m, SVECTOR *v) {
    func_80097E4C(m, v->vx, v->vy, v->vz);
}

static inline void ZeroT18(MATRIX *m) {
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}

static inline void Fall18(Vec18 *pe, Vec18 *sp) {
    Vec18 a, b;

    func_80099718(&b, sp, 0xCC);
    func_80099DCC(&a, &b, 12);
    func_800997D0(pe, &a);
}

static inline void Aim18(Shape18 *o, Vec18 *pos, Vec18 *e, Vec18 *a, SVECTOR *u, Vec18 *b, Vec18 *c,
                         Vec18 *d, Rig18 *r, MATRIX *m, Vec18 *pe) {
    SVECTOR w;
    Vec18 f, g;

    {
        Pack18 p = r->m_04->m_08;

        u->vx = p.x * 4;
        u->vy = p.y * 4;
        u->vz = p.z * 4;
    }
    {
        Pack18 p = r->m_04->m_0C;

        w.vx = p.x * 4;
        w.vy = p.y * 4;
        w.vz = p.z * 4;
    }
    Rot18(m, u);
    ZeroT18(m);
    func_80099898(&f, b, d);
    VecCopyL18(e, &f);
    f = *e;
    func_80099898(&g, a, c);
    VecCopyL18(e, &g);
    Apply18(&g, m, e);
    func_800997D0(&g, &f);
    VecCopyL18((Vec18 *)o->m_114.t, pe);
    Apply18(pos, &o->m_114, &g);
}

#define ABS18(x) (((x) ^ ((x) >> 31)) - ((x) >> 31))

// One frame of the shape's flight: moved by its speed, turned, and landed
void func_80036964(Shape18 *o) {
    Vec18 *sp = &o->m_D4;
    Vec18 *sp2 = sp;
    int hit;

    o->m_171 = 0;
    o->m_172 = o->m_173;
    VecCopyL18(&o->m_C8, sp);
    o->m_E0 = o->m_E4;
    if (o->m_154->m_189 < -2) {
        o->m_D4.x = 0;
        o->m_D4.z = 0;
    }
    o->m_D4.y -= 0x7F8;
    Fall18(&o->m_E8, sp);
    {
        MATRIX n, m;

        func_800372E8(&m, &o->m_10);
        ZeroT18(&m);
        o->m_114 = m;
        func_80098674(&o->m_80, &o->m_114, &n);
        func_8009887C(o->m_114.t, n.t);
        func_800997D0((Vec18 *)n.t, (Vec18 *)o->m_80.t);
        o->m_114 = n;
    }
    {
        int k = 0xC00;

        o->m_10.vx = o->m_10.vx * k >> 12;
        o->m_10.vz = o->m_10.vz * k >> 12;
    }
    Vec18 pos;
    {
        Vec18 e;
        Vec18 a;
        SVECTOR u;
        MATRIX *pm;
        Vec18 c, b, d;
        Bike18 *bk = o->m_154;
        int k = 12 - bk->m_328.m_04->m_1C;
        Rig18 *r = &bk->m_370;
        if (1) {
            Vec18 t, v, w;

            VecFromS18(&v, &r->m_10->m_18);
            func_80099DA0(&t, &v, k);
            VecCopyL18(&a, &t);
            VecFromS18(&w, &r->m_10->m_10);
            func_80099DA0(&t, &w, k);
            VecCopyL18(&b, &t);
            func_80099DA0(&t, o->m_154->m_328.m_08->m_1BC, k);
            VecCopyL18(&c, &t);
            func_80099DA0(&t, o->m_154->m_328.m_08->m_13C, k);
            VecCopyL18(&d, &t);
            MATRIX m;
            pm = &m;
        }
        hit = 0;
        Aim18(o, &pos, &e, &a, &u, &b, &c, &d, r, pm, &o->m_E8);
    }
    Vec18 last = pos;
    VecCopyL18(&o->m_15C, &pos);
    {
        int r = func_8001B350(&o->m_134, &pos);

        if (r == -1) {
            int h = func_8001AFF4(o->m_134.m_00, &pos, &o->m_148) + 0x333;

            func_80099D48(&o->m_148, 12);
            if (pos.y < h) {
                pos.y = h;
                hit = 2;
            }
        } else {
            hit = 1;
            func_80096E28((char *)o->m_134.m_00 + (r * 4 + 0x1C), &o->m_148, 14);
        }
    }
    if (hit) {
        Vec18 d, n, e;
        int l;

        d = last;
        func_80099834(&d, &pos);
        l = func_80099B88(&d, &o->m_148) - 10;
        n = o->m_148;
        func_8009964C(&n, l >> 2);
        func_80099D48(&n, 14);
        func_80099834(&d, &n);
        if (hit == 1) {
            func_80099834(&d, &n);
        }
        func_800997D0(&pos, &d);
        func_800998D0(&e, &pos, &last);
        func_800997D0(&o->m_E8, &e);
        l = func_80099B88(sp, &o->m_148);
        n = o->m_148;
        func_8009964C(&n, l >> 2);
        func_80099D48(&n, 14);
        if ((u8)(o->m_16C - 4) < 2) {
            int u;

            e.x = o->m_D4.x;
            e.y = 0;
            e.z = o->m_D4.z;
            u = (u32)func_8009923C(&e) >> 12;
            if (u >= 2) {
                if (hit != 2) {
                    goto turn;
                }
                o->m_10.vy += (u << 12) / 360;
            }
            if (hit == 2) {
                func_80099D48(&n, 1);
            }
        turn:
            func_80099834(sp, &n);
            {
                Vec18 a, b;

                func_80099718(&a, sp, 0xF33);
                func_8009975C(&b, &a, 0x1000);
                VecCopyL18(sp, &b);
            }
            if (hit == 1 && o->m_168 && ABS18(o->m_D4.x) > 3000 && ABS18(o->m_D4.z) > 3000 &&
                *o->m_168 != -1 && o->m_154->m_189 == -2) {
                o->m_16D = hit;
                o->m_168 = D_800C7601 + o->m_16C * 10;
            }
            if (o->m_168 && ABS18(o->m_D4.x) < 1000 && ABS18(o->m_D4.z) < 1000 && *o->m_168 != -1) {
                o->m_16D = 1;
            }
        } else {
            func_80099834(sp2, &n);
            func_80099DCC(&e, &n, 1);
            func_80099834(sp2, &e);
            func_8009964C(sp2, 0xDAC);
            func_80099D48(sp2, 12);
        }
        if (o->m_154->m_189 >= 0) {
            int c = o->m_16C;

            if (!(c == 2 && hit == 1) && !((u8)(o->m_16C - 4) < 2 && hit == 1)) {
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
        o->m_D4.x *= 0xFD2;
        o->m_D4.z *= 0xFD2;
        o->m_D4.x >>= 12;
        o->m_D4.z >>= 12;
    }
    o->m_E4 = func_8009923C(sp);
    VecCopyL18((Vec18 *)o->m_114.t, &o->m_E8);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_18", func_80036964);
#endif

void func_800372E8(void *a, SVECTOR *v) {
    func_80097E4C(a, v->vx, v->vy, v->vz);
}

void func_80037318(Menu18 *o, void *s, int dir, Item18 *it) {
    int wrapped = 0;
    int back = 0;

    if (dir) {
        Page18 *p = func_8003AA90(s, o->m_0C);

        if (p) {
            if (o->m_30) {
                o->m_2C = it->m_04;
            } else if (dir > 0) {
                int last;

                o->m_2C++;
                o->m_2E++;
                switch (o->m_2F) {
                case 0:
                    if (o->m_2E >= p->m_24) {
                        o->m_2E = 0;
                    }
                    break;
                case 1:
                case 2:
                    if (p->m_24 < o->m_2E) {
                        o->m_2E = p->m_24;
                    }
                    break;
                }
                if (o->m_31) {
                    int d = o->m_2D;

                    if (d != -1 && o->m_32) {
                        o->m_2C = d;
                    }
                }
                o->m_32 = 0;
                last = p->m_24 - 1;
                if (last < o->m_2C) {
                    if (o->m_2F) {
                        if (o->m_2F > 0) {
                            switch (o->m_2F) {
                            case 1:
                                o->m_2C = last;
                                wrapped = 1;
                                break;
                            case 2:
                                o->m_2C = last;
                                break;
                            }
                        }
                    } else {
                        o->m_2C = 0;
                    }
                }
            } else if (dir < 0) {
                o->m_2C--;
                o->m_2E--;
                if (o->m_2E < 0) {
                    switch (o->m_2F) {
                    case 0:
                        o->m_2E = p->m_24 - 1;
                        break;
                    case 1:
                    case 2:
                        o->m_2E = 0;
                        break;
                    }
                }
                if (o->m_31) {
                    int d = o->m_2D;

                    back = 1;
                    if (d != -1 && !o->m_32) {
                        o->m_2C = d;
                    }
                }
                o->m_32 = 1;
                if (o->m_2C < 0) {
                    switch (o->m_2F) {
                    case -1: // an empty case for the compare tree: 0 first, then 1 and 2
                        break;
                    case 0:
                        o->m_2C = p->m_24 - 1;
                        break;
                    case 1:
                        o->m_2C = 0;
                        wrapped = 1;
                        break;
                    case 2:
                        o->m_2C = 0;
                        break;
                    }
                }
            }
            if (!wrapped) {
                Ent18 *e = func_8003B3C4(s, &p->m_28[o->m_2C]);
                int f;

                if (!back) {
                    f = e->m_28;
                } else {
                    f = !e->m_28;
                }
                if (e) {
                    func_80019578(e->m_30, e->m_2C, f, -1);
                }
            }
        }
    }
    o->m_2D = o->m_2C;
}
