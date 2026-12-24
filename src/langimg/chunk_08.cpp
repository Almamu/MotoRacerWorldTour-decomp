#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "mulshift.h"

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecZero(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void VecCopy(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

/* The game's code built with GCC 2.91.66
 * (docs/matching/issue-9-langimg-chunk08.md). */

extern "C" {
// An animation channel (0x1C bytes)
struct AnimChan {
    int m_00; // the value
    int m_04; // the target
    int m_08;
    int m_0C;
    int m_10;
    u8 m_14[8];
};

// A rider's pose state
struct Pose {
    u8 m_00[0xC];
    int m_0C; // 0x0C: holding
    int m_10;
    u32 m_14; // 0x14: until
    Vector3 m_18;
    Vector3 m_24;
    int m_30;
    Vector3 m_34;
    Vector3 m_40;
    int m_4C, m_50, m_54, m_58, m_5C, m_60;
    int m_64;
    AnimChan m_68, m_84, m_A0, m_BC, m_D8;
    int m_F4, m_F8, m_FC, m_100, m_104, m_108;
    u8 m_10C, m_10D;
    short m_10E;
    int m_110;
    u8 m_114[4];
    u16 m_118;
    u8 m_11A[4];
    short m_11E, m_120, m_122, m_124; // 0x11E: the lean's turns and shifts
    short m_126, m_128, m_12A;        // 0x126: the joint's position's bounds
    short m_12C, m_12E, m_130;
    u16 m_132; // 0x132: the bounce's scale
    u8 m_134[8];
    u16 m_13C, m_13E; // 0x13C: the limits to hold at
    u16 m_140;        // 0x140: how long
    u8 m_142;
};

// What the pose follows
struct PoseInput {
    u8 m_00[0x59];
    s8 m_59;
    u8 m_5A[0xA];
    Vector3 m_64;
    short m_70; // 0x70: three angles, the lean first
    short m_72;
    short m_74;
    u8 m_76[0x9A];
    int m_110; // 0x110: the speed
    u8 m_114[0x35];
    s8 m_149; // 0x149: in the air
};

// The animated object
struct PoseObj {
    u8 m_00[0x30];
    PoseInput *m_30;
    u8 m_34[0x374];
    AnimChan m_3A8;
    AnimChan *m_3C4;
};

// The animations (0x38 bytes apart)
struct PoseAnims {
    u8 m_00[0x1C];
    u8 m_1C[0x38];
    u8 m_54[0x38];
    u8 m_8C[0x38];
    u8 m_C4[0x38];
    u8 m_FC[0x38];
    u8 m_134[0x1C];
};

void func_80022A68(Pose *p, PoseObj *o, PoseAnims *a);
int func_80022BA8(Pose *p);
void func_8006BB9C(AnimChan *c, int a);
void func_80091544(AnimChan *c, void *anim);
void func_80091FB4(AnimChan *c, int t, void *a, void *b);
void func_80022CCC(void);
void func_80022CD4(MATRIX *a, SVECTOR *v);
void func_80022D04(SVECTOR *out, Vector3 *in);
Vector3 *func_80022D20(Vector3 *out, Vector3 *in);
void func_80022D44(Vector3 *v, int shift, int a, int b);
void func_80022DE4(Vector3 *v, int shift, int a, int as, int b, int bs);
int func_80022FA4(Vector3 *a, Vector3 *b, int s);
Vector3 *func_80099B60(Vector3 *out, Vector3 *a, Vector3 *b, int shift); // a cross product
void func_80023004(Vector3 *v, Vector3 n);
void func_8002309C(Vector3 *v, Vector3 n);
void func_80023140(Vector3 *v, int len, int shift);
int func_80097A68(int a, int shift, int b);           // (a << shift) / b
int func_8009931C(Vector3 *v);                        // its length
Vector3 *func_800994F0(Vector3 *v, int a, int shift); // v * a >> shift
}

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_08", func_80021154);

#ifdef NON_MATCHING
/* A first draft (383 instructions of 389, 40 opcode runs out of place).
 * The calls and their arguments are the original's; what differs is
 * mostly which addresses stay in saved registers (the original computes
 * &a again for each call, keeps &m2 and &d) and scheduling around the
 * steering's m_5C, its clamp and the joint's angles. */
// What an animation channel's m_04 points at, for func_80022454: a joint's
// angles, 10 bits each
struct Joint08 {
    u8 m_00[0xC];
    int m_0C : 10; // its x
    int m_0C_hi : 22;
    u8 m_10[0x18];
    unsigned m_28_lo : 10;
    unsigned m_28_y : 10; // 0x28, bits 10 to 19
    unsigned m_28_z : 10; // bits 20 to 29
    unsigned m_28_hi : 2;
};

// What its m_10 points at: a position
struct JointPos08 {
    u8 m_00[0x18];
    short m_18, m_1A, m_1C;
};

static inline void SVecSet08(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void VecZero08(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

extern "C" {
void func_80022454(Pose *p, PoseObj *o, PoseAnims *an);
void func_800916B0(AnimChan *c, int a, int b, void *p, void *q, void *r, void *s);
Vector3 *func_800997A4(Vector3 *a, Vector3 *b);
Vector3 *func_8009975C(Vector3 *out, Vector3 *v, int k);
void func_800980F4(MATRIX *m);
int func_8006BBC4(AnimChan *c, int dt);
extern int D_800D6100; // the frame's time
}

/* The rider's pose from the input: the lean (m_70, 0x149's flag) blends
 * the channel at 0x68; the input's angles make a matrix that turns m_18
 * and m_24 (their difference scaled by m_132 kept in d); the steering
 * (m_74) follows m_5C, which picks the left or right animation; the joint's
 * angles at m_3A8 are set from the input and its position moved by d,
 * clamped to m_126..m_130; the channel at 0xD8 then blends m_134 in. */
void func_80022454(Pose *p, PoseObj *o, PoseAnims *an) {
    PoseInput *in = o->m_30;
    SVECTOR ang;
    MATRIX m;
    MATRIX m2;
    Vector3 a;
    Vector3 b;
    Vector3 c;
    Vector3 d;
    Vector3 e;
    Vector3 z;
    int lean;
    int speed;
    int w;
    int k;
    int st;
    int dt;
    int v;
    void *anim;
    JointPos08 *q;
    int x, y, zz;

    k = in->m_110;
    if (k < 0) {
        k = -k;
    }
    speed = k;
    k /= 24;
    lean = in->m_70;
    if (k > 0x1000) {
        k = 0x1000;
    }
    if (in->m_149) {
        p->m_68.m_04 = k;
        p->m_68.m_08 = 0x3D7;
        p->m_68.m_0C = 0x333;
    } else {
        p->m_68.m_04 = 0;
        p->m_68.m_08 = 0x666;
        p->m_68.m_0C = 0x800;
    }
    func_8006BBC4(&p->m_68, D_800D6100);
    w = p->m_68.m_00;
    if (w > 0x1000) {
        w = 0x1000;
    }
    if (w < 0) {
        w = 0;
    }
    st = in->m_74;
    SVecSet08(&ang, in->m_70, in->m_72, st);
    func_80022CD4(&m, &ang);
    VecZero08((Vector3 *)m.t);
    VecCopy((Vector3 *)m.t, &in->m_64);
    m2 = m;
    func_800980F4(&m2);
    func_80098768(&m2, &p->m_18.vx, &a.vx);
    func_800997D0(&a.vx, &m2.t[0]);
    func_800997A4(&b, &a);
    func_800998D0(&c, &b, &p->m_24);
    func_800997A4(&e, &b);
    func_8009975C(&d, &e, p->m_132);
    VecZero(&z);
    func_80098768(&m, &z.vx, &e.vx);
    func_800997D0(&e.vx, &m.t[0]);
    VecCopy(&p->m_18, &e);
    VecCopy(&p->m_24, &b);
    dt = D_800D6100;
    if (in->m_59) {
        p->m_5C = p->m_5C * 3 / 4 + st * 12 / 4;
        p->m_5C -= (st - p->m_58) * 6;
    }
    p->m_58 = st;
    v = p->m_5C;
    if (v < -0x1000) {
        v = -0x1000;
    } else if (v > 0x1000) {
        v = 0x1000;
    }
    anim = an->m_54;
    if (v < 0) {
        anim = an->m_8C;
    }
    if (v < 0) {
        v = -v;
    }
    func_800916B0(&o->m_3A8, v, w, anim, an->m_1C, an->m_1C + 0x1C, anim);
    o->m_3C4 = &o->m_3A8;
    ((Joint08 *)o->m_3A8.m_04)->m_28_z = st / 12;
    ((Joint08 *)o->m_3A8.m_04)->m_28_y = st / 10;
    q = (JointPos08 *)o->m_3A8.m_10;
    x = q->m_18 + d.vx;
    y = q->m_1A + d.vy;
    zz = q->m_1C + d.vz;
    if (lean > 0) {
        ((Joint08 *)o->m_3A8.m_04)->m_0C -= lean * p->m_120 >> 14;
    } else {
        ((Joint08 *)o->m_3A8.m_04)->m_0C -= lean * p->m_11E >> 14;
        y -= lean * p->m_122 >> 10;
        zz -= lean * p->m_124 >> 10;
    }
    if (p->m_126 < x) {
        x = p->m_126;
    }
    if (p->m_128 < y) {
        y = p->m_128;
    }
    if (p->m_12A < zz) {
        zz = p->m_12A;
    }
    if (x < p->m_12C) {
        x = p->m_12C;
    }
    if (y < p->m_12E) {
        y = p->m_12E;
    }
    if (zz < p->m_130) {
        zz = p->m_130;
    }
    ((JointPos08 *)o->m_3A8.m_10)->m_18 = x;
    ((JointPos08 *)o->m_3A8.m_10)->m_1A = y;
    ((JointPos08 *)o->m_3A8.m_10)->m_1C = zz;
    if (speed < 0x1000 && !in->m_149) {
        p->m_D8.m_04 = 0;
        p->m_D8.m_08 = 0x4CC;
        p->m_30 += D_800D6100;
    } else {
        p->m_D8.m_04 = 0x1000;
        p->m_D8.m_08 = 0x266;
        p->m_30 = 0;
    }
    func_8006BBC4(&p->m_D8, dt);
    func_80091FB4(&o->m_3A8, p->m_D8.m_00, an->m_134, &o->m_3A8);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_08", func_80022454);
#endif

/* Holds a pose while the input stays small, for m_140; or blends
 * towards the side the input leans to. */
void func_80022A68(Pose *p, PoseObj *o, PoseAnims *a) {
    PoseInput *in = o->m_30;
    int x = in->m_110;
    int y = in->m_70;

    if (p->m_0C || (IABS(x) < p->m_13C && IABS(y) < p->m_13E)) {
        if (!p->m_0C) {
            int now = D_800D60FC;

            p->m_0C = 1;
            p->m_14 = now + p->m_140;
        } else if (D_800D60FC > p->m_14) {
            p->m_0C = 0;
        }
        func_80091544(&o->m_3A8, a->m_C4);
    } else {
        int lean = in->m_74;
        int t = (abs(lean) << 12) / p->m_118;

        if (t > 0x1000) {
            t = 0x1000;
        }
        if (lean < 0) {
            func_80091FB4(&o->m_3A8, t, a->m_1C, a->m_8C);
        } else {
            func_80091FB4(&o->m_3A8, t, a->m_1C, a->m_54);
        }
    }
    do {
        o->m_3C4 = &o->m_3A8;
    } while (0);
}

int func_80022BA8(Pose *p) {
    Vector3 z;

    VecZero(&z);
    p->m_0C = 0;
    p->m_10 = 0;
    p->m_14 = 0;
    VecCopy(&p->m_18, &z);
    VecZero(&z);
    VecCopy(&p->m_24, &z);
    VecZero(&p->m_34);
    VecZero(&p->m_40);
    p->m_4C = 0;
    p->m_50 = 0;
    p->m_54 = 0;
    p->m_58 = 0;
    p->m_5C = 0;
    p->m_60 = 0;
    p->m_64 = 2;
    func_8006BB9C(&p->m_A0, 0);
    func_8006BB9C(&p->m_BC, 0);
    func_8006BB9C(&p->m_D8, 0);
    func_8006BB9C(&p->m_84, 0);
    func_8006BB9C(&p->m_68, 0);
    p->m_F4 = 0;
    p->m_F8 = 0;
    p->m_FC = 0;
    p->m_100 = 0;
    p->m_104 = 0;
    p->m_108 = 0;
    p->m_30 = 0xFB;
    p->m_10E = 0;
    p->m_142 = 0;
    p->m_10C = 0;
    p->m_10D = 0;
    p->m_110 = 0;
    return 1;
}

void func_80022CCC(void) {
}

void func_80022CD4(MATRIX *a, SVECTOR *v) {
    func_80097E4C(a, v->vx, v->vy, v->vz);
}

void func_80022D04(SVECTOR *out, Vector3 *in) {
    short *s = (short *)in;
    int x = s[0];
    int y = s[2];
    int z = s[4];

    out->vx = x;
    out->vy = y;
    out->vz = z;
}

/* The vector turned a quarter about y, in the plane. */
Vector3 *func_80022D20(Vector3 *out, Vector3 *in) {
    int z = in->vz;

    out->vy = 0;
    out->vx = z;
    out->vz = -in->vx;
    return out;
}

void func_80022D44(Vector3 *v, int shift, int a, int b) {
    Vector3 t;
    int one;

    func_80022D20(&t, v);
    one = 1 << shift;
    func_80023140(&t, one, shift);
    func_800994F0(&t, a << (shift - b), shift);
    func_800997D0(&v->vx, &t.vx);
    func_80023140(v, one, shift);
}

/* Turns v by up to 0.3 (as 4.12) about y and about its side, each angle
 * clamped and with its own fraction bits; v renormalized if it turned.
 * The first angle is also kept in b, which the test reads. */
void func_80022DE4(Vector3 *v, int shift, int a, int as, int b, int bs) {
    Vector3 t, u;
    int la = 0x4CC;
    int lb;
    int still;
    int cb, ca;

    if (bs > 12) {
        la <<= bs - 12;
    } else if (bs < 12) {
        la >>= 12 - bs;
    }
    lb = 0x4CC;
    if (as > 12) {
        lb <<= as - 12;
    } else if (as < 12) {
        lb >>= 12 - as;
    }
    if (b < -la) {
        cb = -la;
    } else if (b <= la) {
        cb = b;
    } else {
        cb = la;
    }
    b = cb;
    if (a < -lb) {
        ca = -lb;
    } else if (a <= lb) {
        ca = a;
    } else {
        ca = lb;
    }
    still = 1;
    if (b) {
        func_80022D20(&t, v);
        func_80023140(&t, 1 << shift, shift);
        func_800994F0(&t, cb << (shift - bs), shift);
        func_800997D0(&v->vx, &t.vx);
        still = 0;
    }
    if (ca) {
        func_80022D20(&t, v);
        func_80099B60(&u, &t, v, shift);
        func_80023140(&u, 1 << shift, shift);
        func_800994F0(&u, ca << (shift - as), shift);
        func_800997D0(&v->vx, &u.vx);
        still = 0;
    }
    if (!still) {
        func_80023140(v, 1 << shift, shift);
    }
}

/* The cross product's y, in fixed point with s fraction bits. */
int func_80022FA4(Vector3 *a, Vector3 *b, int s) {
    return MULSHIFT(a->vz, b->vx, s) - MULSHIFT(a->vx, b->vz, s);
}

/* v's y on the plane through 0 with normal n, 4.12. */
void func_80023004(Vector3 *v, Vector3 n) {
    int y = 0;

    if (n.vy) {
        int a = MULSHIFT(v->vx, n.vx, 12);

        y = a + MULSHIFT(v->vz, n.vz, 12);
        y = -((y << 12) / n.vy);
    }
    v->vy = y;
}

/* As func_80023004, with 26 fraction bits. */
void func_8002309C(Vector3 *v, Vector3 n) {
    int y = 0;

    if (n.vy) {
        int a = MULSHIFT(v->vx, n.vx, 26);

        y = a + MULSHIFT(v->vz, n.vz, 26);
        y = -func_80097A68(y, 26, n.vy);
    }
    v->vy = y;
}

/* v scaled to the length len. */
void func_80023140(Vector3 *v, int len, int shift) {
    int l = func_8009931C(v);

    if (l) {
        int f = func_80097A68(len, shift, l);

        v->vx = MULSHIFT(v->vx, f, shift);
        v->vy = MULSHIFT(v->vy, f, shift);
        v->vz = MULSHIFT(v->vz, f, shift);
    }
}

/* The motor's derived constants, from its definition: two moments (m_F4
 * and m_F0, from the lengths at 0xF8 and 0xFC by the mass m_148), halves
 * and tenths of a few others, the wheel's circumference and its inverse
 * (from the radius m_62), the curve's two lines (m_10 to m_1C, through
 * m_2C, m_40 at m_3C and m_38 at m_34); then the gears (func_8002385C). */
void func_8002320C(Motor *m) {
    int mass = m->m_148;
    int a = m->m_F8 * mass;
    int b;
    int r;
    int c;

    m->m_15C = 0x1921;
    m->m_F4 = MULSHIFT(a, m->m_F8, 12) / 12;
    m->m_F4 += MULSHIFT((int)m->m_14A, (int)m->m_14A, 12);
    b = mass * m->m_FC;
    m->m_F4 += MULSHIFT(b, m->m_FC, 12);
    m->m_F0 = MULSHIFT(a, m->m_F8, 12) / 12;
    m->m_F0 += MULSHIFT(b, m->m_FC, 12);
    r = m->m_62;
    c = r * 25734;
    m->m_14E = m->m_14C / 2;
    m->m_A0 = m->m_9C * 98 / 10;
    m->m_B4 = m->m_AC / 2;
    m->m_B8 = m->m_B0 / 2;
    m->m_00 = 0x1000000 / (c / 4096);
    m->m_04 = MULSHIFT(0x3243000, r, 12) / 60;
    m->m_08 = m->m_68 * m->m_68 / 4096 * 4 / 3;
    m->m_0C = MULSHIFT(mass, r * r, 12);
    m->m_10 = m->m_2C;
    m->m_14 = ((m->m_40 - m->m_2C) << 12) / m->m_3C;
    m->m_1C = (m->m_38 - m->m_40) << 12;
    m->m_1C /= m->m_34 - m->m_3C;
    m->m_18 = m->m_38 - MULSHIFT(m->m_1C, m->m_34, 12);
    func_8002385C(m);
}

int func_8002357C(Motor *m, int x, int i) {
    return MULSHIFT(x, MULSHIFT(m->m_ratio[i], 0xE66000 / m->m_62, 12), 24);
}

#ifdef NON_MATCHING
/* Registers: the original holds the shift 12 in one register for the last
 * three multiplies, the first with its own; all four through one local is
 * 45 off (two instructions more), the last three only 56 (from 48) */
u32 func_800235F8(Motor *m, int x) {
    int a, b, k, y;
    int s = 12;

    if (x < m->m_26) {
        x = m->m_26;
    }
    a = MULSHIFT(x, m->m_34, s);
    b = a;
    if (b < m->m_3C) {
        k = m->m_14;
        y = m->m_10;
    } else {
        k = m->m_1C;
        y = m->m_18;
    }
    y += MULSHIFT(b, k, s);
    return (u32)MULSHIFT(y << 12, 0x80000000u / MULSHIFT(a << 12, 0x1AC, s), s) >> 7;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_08", func_800235F8);
#endif
