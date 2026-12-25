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
    s8 m_10C, m_10D;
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
    s8 m_142;
};

// What the pose follows (the bike)
struct PoseInput {
    u8 m_00[0x58];
    s8 m_58; // 0x58: 3 in some mode
    s8 m_59;
    u8 m_5A[0xA];
    Vector3 m_64;
    short m_70; // 0x70: three angles, the lean first
    short m_72;
    short m_74;
    u8 m_76[0x86];
    Vector3 m_FC;
    u8 m_108[4];
    int m_10C;
    int m_110; // 0x110: the speed
    u8 m_114[8];
    Vector3 m_11C;
    u8 m_128[0x21];
    s8 m_149; // 0x149: in the air
    u8 m_14A[2];
    s8 m_14C;
    u8 m_14D[7];
    int m_154;
    s8 m_158;
    u8 m_159[0x2E7];
    int m_440;
    int m_444;
    u8 m_448[0x91];
    s8 m_4D9;
    u8 m_4DA[0x5A];
    int m_534;
    u8 m_538[0x1C];
    int m_554;
};

// The animated object
struct PoseObj {
    u8 m_00;
    u8 m_01;
    u8 m_02[0x2E];
    PoseInput *m_30;
    u8 m_34[0x10];
    s8 m_44;
    u8 m_45[0x363];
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

// What an animation channel's m_04 points at, for func_80022454: a joint's
// angles, 10 bits each
struct Joint08 {
    u8 m_00[0xC];
    int m_0C : 10; // its x
    int m_0C_y : 10;
    int m_0C_z : 10; // bits 20 to 29
    int m_0C_hi : 2;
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

// An animation (0x1C bytes), as func_80021154 indexes them
struct Anim08 {
    u8 m_00[0x1C];
};

// A joint's position, as three shorts
struct SVec08 {
    short vx, vy, vz;
};

extern short D_800BF3A0[][2]; // sines and cosines
extern int D_800D60FC;

static inline void RotY08(MATRIX *m, int a) {
    int cs = D_800BF3A0[a & 0xFFF][1];
    int sn = D_800BF3A0[a & 0xFFF][0];

    m->m[1][1] = 0x1000;
    m->m[1][0] = 0;
    m->m[0][1] = 0;
    m->m[2][1] = 0;
    m->m[1][2] = 0;
    m->m[0][2] = sn;
    m->m[2][2] = cs;
    m->m[0][0] = cs;
    m->m[2][0] = -sn;
}

static inline void SVecToVec08(Vector3 *d, SVec08 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SVecCopy08(SVec08 *d, SVECTOR *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecLoad08(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

extern "C" {
void func_800916B0(AnimChan *c, int a, int b, void *p, void *q, void *r, void *s);
void func_800980F4(MATRIX *m);
int func_8006BBC4(AnimChan *c, int dt);
extern int D_800D6100; // the frame's time
void func_80021154(Pose *p, PoseObj *o, Anim08 *an, int flag);
void func_80051940(PoseObj *o, int x);
int func_80098D1C(int i);
}

static inline void Look08(PoseInput *in, Vector3 *v, MATRIX *m, Vector3 *rr) {
    VecLoad08(v, &in->m_FC);
    RotY08(m, -in->m_72);
    VecZero(rr);
    VecZero((Vector3 *)m->t);
    func_80098768(m, &v->vx, &rr->vx);
    func_800997D0(&rr->vx, m->t);
    VecLoad08(v, rr);
}

// The joint's position turned by the bike's angles (without the lean),
// then back by all three
static inline void Place08(PoseObj *o, PoseInput *in, Vector3 *a, SVECTOR *s1, SVECTOR *s2,
                           Vector3 *bb, SVECTOR *sv, MATRIX *m1, MATRIX *m2, Vector3 *cc) {
    Vector3 *t;
    MATRIX *pm;

    SVecToVec08(a, (SVec08 *)&((JointPos08 *)o->m_3A8.m_10)->m_18);
    SVecSet08(s1, 0, in->m_72, in->m_74);
    SVecSet08(s2, in->m_70, in->m_72, in->m_74);
    func_80022CD4(m1, s1);
    t = &in->m_64;
    VecZero08((Vector3 *)m1->t);
    VecLoad08((Vector3 *)m1->t, t);
    func_80022CD4(m2, s2);
    pm = m2;
    VecZero08((Vector3 *)m2->t);
    VecLoad08((Vector3 *)m2->t, t);
    func_800980F4(pm);
    func_80098768(m1, &a->vx, &bb->vx);
    func_800997D0(&bb->vx, m1->t);
    func_80098768(pm, &bb->vx, &cc->vx);
    func_800997D0(&cc->vx, m2->t);
    func_80022D04(sv, cc);
    SVecCopy08((SVec08 *)&((JointPos08 *)o->m_3A8.m_10)->m_18, sv);
}

/* The rider's animation while riding: the lean's channel (0xA0) follows
 * the steering, and blends the turning animations; the jumps (m_64's
 * states, m_50) or the bumps (m_38, m_44) blend the crouch; the joint's
 * angles and position follow the lean and the steering; the rider looks
 * back (m_10E, m_142) when the bike stays slow for a while.
 * The clamps are written as ?: chains, dy's sum goes to a second
 * variable (dy2), and the frame time is read into a local before each
 * += (the original's load order). The do { } while (0) around the
 * joint's x limit (the permuter's) gives its x/y clamps the original's
 * $a1/$a2. */
void func_80021154(Pose *p, PoseObj *o, Anim08 *an, int flag) {
    PoseInput *in = o->m_30;
    Vector3 pos;
    Vector3 z;
    int dt = D_800D6100;
    int speed = in->m_110;
    int lean = in->m_70;
    int rot = (in->m_154 << 12) / 25736;
    int steer = in->m_74;
    int air;
    int on;
    int x, x2, x3, x3b, x4, x5, x6, x7, y7, x8, x9, x10;
    int y3, y4, y10;
    int k;
    int w;
    int amp, n, lim;
    int r;
    int dy;
    int dy2;
    int bl;
    int as;
    unsigned st0;
    int st5;
    int d;
    unsigned st;
    void *a0, *a1, *a2;
    Anim08 *an2;
    AnimChan *chan;
    void *b, *c;
    unsigned hold;

    air = 0;
    if (!flag && in->m_59) {
        air = in->m_4D9 != 0;
    }
    on = 0;
    if (flag) {
        on = in->m_14C != 0;
    } else if (air) {
        on = 1;
    }
    if (!on || abs(steer) < 0x80) {
        p->m_A0.m_08 = 0x47A;
        p->m_A0.m_0C = 0x555;
        p->m_A0.m_04 = 0;
        func_8006BBC4(&p->m_A0, dt);
    } else if (steer > 0x80) {
        p->m_A0.m_08 = 0x47A;
        p->m_A0.m_04 = 0x1000;
        func_8006BBC4(&p->m_A0, dt);
    } else if (steer < -0x80) {
        p->m_A0.m_08 = 0x47A;
        p->m_A0.m_04 = -0x1000;
        func_8006BBC4(&p->m_A0, dt);
    }
    x = p->m_A0.m_00;
    k = abs(x);
    if (k > 0x1000) {
        k = 0x1000;
    }
    if (k < 0x800) {
        k *= 2;
        a0 = an2 = &an[2];
        a1 = &an[14];
        a2 = &an[13];
    } else {
        k = (k - 0x800) * 0x1E66 / 4096;
        if (x < 0) {
            a0 = &an[5];
            an2 = &an[2];
            a2 = an2;
            a1 = an2;
        } else {
            a0 = &an[3];
            an2 = &an[2];
            a2 = an2;
            a1 = an2;
        }
    }
    pos = in->m_11C;
    if (flag) {
        st = p->m_64;
        st0 = st;
        if ((st == 0 && in->m_158) || st == 1 || st == 2) {
            if (st0 == 0 && p->m_60 <= pos.vy) {
                p->m_64 = 1;
                st = 1;
            }
            if (st < 2) {
                x2 = p->m_60 += -(p->m_50 * 0x1999) / 4096;
                if (x2 < 0) {
                    p->m_60 = x2 + -x2 / 12;
                }
                if (p->m_64 == 1) {
                    p->m_50 += p->m_60 * dt / 1000;
                    if (p->m_50 > 0) {
                        p->m_50 = 0;
                    }
                }
            } else {
                p->m_50 = func_8006BBC4(&p->m_84, dt);
            }
            if (p->m_64 == 1) {
                if (p->m_60 >= 0) {
                    p->m_64 = 2;
                }
                x2 = p->m_50;
                if (x2 < -0xFFF) {
                    p->m_64 = 2;
                    p->m_50 = -0x1000;
                }
                if (!in->m_158) {
                    p->m_64 = 2;
                }
                if (p->m_64 == 2) {
                    func_8006BB9C(&p->m_84, p->m_50);
                    p->m_84.m_04 = 0;
                    x2 = 0x555;
                    p->m_84.m_0C = x2;
                    p->m_84.m_08 = 0x5C2;
                    if (!in->m_158) {
                        p->m_84.m_08 = 0x666;
                    }
                }
            } else if (p->m_64 == 2) {
                x2 = p->m_50;
                if (x2 < -0xFFF) {
                    p->m_50 = -0x1000;
                    x2 = p->m_50;
                }
                if (x2 >= -0xF) {
                    p->m_50 = 0;
                    p->m_64 = 3;
                }
            }
        } else if (in->m_158) {
            p->m_60 = 0;
            x2 = p->m_50;
            if (x2) {
                p->m_50 = x2 + -x2 / 4;
            }
        } else {
            p->m_64 = 0;
            p->m_60 = pos.vy;
            x2 = p->m_50;
            if (x2) {
                p->m_50 = x2 + -x2 / 4;
                x2 = p->m_50;
            }
            if (x2 >= -0xF) {
                p->m_50 = 0;
            }
        }
        x2 = p->m_50;
        if (in->m_59) {
            p->m_50 = x2 + (0x1000 - in->m_534);
        } else {
            p->m_50 = x2 + (0x1000 - in->m_440);
        }
        x3b = p->m_50;
        y3 = x3b < -0x1000 ? -0x1000 : x3b > 0 ? 0 : x3b;
        p->m_50 = y3;
    } else {
        p->m_34.vy += -(p->m_40.vy * 0x1400) / 4096;
        d = p->m_34.vy - pos.vy;
        p->m_34.vy += -d / 512;
        if (d < -0x6000) {
            p->m_34.vy += 500;
        }
        p->m_40.vy += d * dt / 1000;
        if (p->m_40.vy < -0x1000) {
            p->m_40.vy = -0x1000;
            p->m_34.vy = pos.vy;
        } else if (p->m_40.vy > 0) {
            p->m_40.vy = 0;
            p->m_34.vy = pos.vy;
        }
    }
    amp = 0x200;
    n = 10;
    p->m_FC = 0;
    p->m_F8 = 0;
    lim = 0x100;
    if (!flag) {
        amp = 0x400;
        n = 20;
        lim = 0x200;
    }
    r = 0;
    if (in->m_158) {
        int sp = in->m_110;

        if (sp >= 0x1000) {
            r = func_80098D1C(1) * amp / 32767;
            if (sp < n << 12) {
                r = r * sp / n / 4096;
            }
        }
    }
    p->m_F4 = x4 = (p->m_F4 + r) / 2;
    if (x4 < -lim) {
        y4 = -lim;
    } else if (x4 <= lim) {
        y4 = x4;
    } else {
        y4 = lim;
    }
    p->m_F4 = y4;
    if (in->m_158) {
        x5 = 0x800;
        x5 -= lean > 0 ? lean << 3 : lean * 8;
        p->m_4C = p->m_4C * 3 / 4 + x5 / 4;
        p->m_4C -= (lean - p->m_54) * 8;
    } else {
        p->m_4C -= p->m_4C / 8;
        if (p->m_4C > 0) {
            p->m_4C--;
            if (p->m_4C < 0) {
                p->m_4C = 0;
            }
        } else if (p->m_4C < 0) {
            p->m_4C++;
            if (p->m_4C > 0) {
                p->m_4C = 0;
            }
        }
    }
    p->m_54 = lean;
    x6 = p->m_4C;
    w = x6 < 0 ? 0 : x6 > 0x1000 ? 0x1000 : x6;
    chan = &o->m_3A8;
    func_800916B0(chan, k, w, a0, a1, a2, a0);
    if (flag) {
        p->m_104 = -p->m_50 * 2;
    } else {
        p->m_104 = -p->m_40.vy;
    }
    if (in->m_59) {
        PoseInput *b = o->m_30;

        if (in->m_58 == 3) {
            p->m_104 -= b->m_554 / 2;
        } else {
            p->m_104 -= b->m_554 / 3;
        }
    } else {
        p->m_104 -= o->m_30->m_444 / 3;
    }
    x7 = p->m_104;
    y7 = x7 < 0 ? 0 : x7 > 0x1000 ? 0x1000 : x7;
    p->m_104 = y7;
    func_800916B0(chan, y7, w, &an[12], chan, chan, &an[11]);
    o->m_3C4 = chan;
    dy = 0;
    z.vx = z.vy = z.vz = 0;
    if (p->m_4C > 0x1000) {
        x8 = (p->m_4C - 0x1000) / 8 >> 2;
        if (flag) {
            if (x8 > 22) {
                x8 = 22;
            }
        } else if (x8 > 22) {
            x8 = (x8 - 22) / 2 + 22;
        }
        ((Joint08 *)o->m_3A8.m_04)->m_0C = x8;
    } else if (p->m_4C < 0) {
        x8 = p->m_4C / 8 >> 2;
        if (flag && x8 < -20) {
            x8 = -20;
        }
        ((Joint08 *)o->m_3A8.m_04)->m_0C = x8;
    }
    if (flag) {
        if (p->m_4C > 0x800) {
            dy = -abs((p->m_4C - 0x800) / 8) >> 4;
        }
    } else {
        dy = -(abs(lean) >> 4);
    }
    x9 = p->m_F4;
    if (flag) {
        x9 -= 0x100;
    } else {
        x9 -= 0x200;
    }
    dy2 = dy + (x9 >> 4);
    do {
        st5 = 0; // the do { } while (0) schedules it after dy's sum, as the original
    } while (0);
    if (!flag) {
        st5 = -steer / 3;
    }
    if (in->m_158) {
        p->m_5C = p->m_5C * 2 / 3 + st5 / 3;
    } else if (flag) {
        p->m_5C = p->m_5C * 15 / 16 + st5 / 16;
    } else {
        p->m_5C = p->m_5C * 31 / 32 + st5 / 32;
    }
    x10 = steer - p->m_58;
    if (flag) {
        x10 *= 2;
        p->m_5C -= x10;
    } else if (abs(x10) >= 3) {
        if (x10 * steer > 0) {
            x10 *= 2;
            p->m_5C -= x10;
        } else {
            p->m_5C -= x10;
        }
    }
    x10 = p->m_5C;
    y10 = x10 < -0x555 ? -0x555 : x10 > 0x555 ? 0x555 : x10;
    p->m_5C = y10;
    ((Joint08 *)o->m_3A8.m_04)->m_0C_z += -y10 >> 2;
    p->m_58 = steer;
    {
        JointPos08 *q = (JointPos08 *)o->m_3A8.m_10;
        int px = q->m_18;
        int py = dy2 + q->m_1A;
        int pz = q->m_1C;

        if (p->m_126 < px) {
            px = p->m_126;
        }
        if (p->m_128 < py) {
            py = p->m_128;
        }
        if (p->m_12A < pz) {
            pz = p->m_12A;
        }
        if (px < p->m_12C) {
            do {
                px = p->m_12C;
            } while (0);
        }
        if (!flag && py < p->m_12E) {
            py = p->m_12E;
        }
        if (pz < p->m_130) {
            pz = p->m_130;
        }
        ((JointPos08 *)o->m_3A8.m_10)->m_18 = px;
        ((JointPos08 *)o->m_3A8.m_10)->m_1A = py;
        ((JointPos08 *)o->m_3A8.m_10)->m_1C = pz;
    }
    as = abs(speed);
    hold = 0;
    if (in->m_59) {
        if (in->m_158 == 3 && as < p->m_13C && in->m_10C < p->m_13C && abs(rot) < p->m_13E) {
            hold = !in->m_149;
        }
        if (o->m_30->m_554) {
            hold = 0;
        }
    } else if (in->m_158 == 3 && as < p->m_13C && in->m_10C < p->m_13C && abs(rot) < p->m_13E) {
        hold = 1;
    }
    if (o->m_01 == 1) {
        hold = 1;
    }
    if (hold) {
        unsigned t = 0xFA;

        if (in->m_58 == 3) {
            t = 0x578;
        }
        if (t < p->m_30) {
            p->m_10E -= D_800D6100 * 11;
            if (p->m_10E < 0) {
                p->m_10E = 0;
            }
            if (p->m_142 == 0) {
                Vector3 v;
                MATRIX m;
                Vector3 rr;

                Look08(in, &v, &m, &rr);
                if (v.vx > 0x100) {
                    p->m_142 = -1;
                } else {
                    p->m_142 = 1;
                }
            }
        }
        {
            int t = D_800D6100;

            p->m_30 += t;
        }
    } else {
        if (p->m_10C) {
            p->m_10E += D_800D6100 * 6;
        } else {
            p->m_10E += D_800D6100 * 18;
        }
        if (p->m_10E > 0x1000) {
            p->m_10E = 0x1000;
            p->m_142 = 0;
        }
        p->m_30 = 0;
    }
    if (p->m_110 == 0 && o->m_44 * 200 + 0xA28 < D_800D60FC && o->m_01 == 1) {
        p->m_10D = 1;
    }
    if (in->m_58 == 3) {
        func_80051940(o, p->m_10E);
    }
    bl = p->m_10E;
    if (bl < 0x1000) {
        if (p->m_10C) {
            if (bl < 0x800) {
                func_80091FB4(chan, bl * 2, &an[15], an2);
            } else {
                func_80091FB4(chan, (bl - 0x800) * 2, an2, chan);
            }
        } else if (p->m_10D) {
            {
                int t = D_800D6100;

                p->m_110 += t;
            }
            if (p->m_110 > 1000) {
                bl = 0x1000;
                p->m_10C = 1;
            } else {
                bl = (p->m_110 << 12) / 1000;
            }
            func_80091FB4(chan, bl, &an[8], &an[15]);
        } else if (p->m_142 < 0) {
            func_80091FB4(chan, bl, &an[7], chan);
        } else {
            func_80091FB4(chan, bl, &an[8], chan);
        }
        o->m_3C4 = chan;
        if (!p->m_10C) {
            Vector3 a;
            SVECTOR s1;
            SVECTOR s2;
            Vector3 bb;
            SVECTOR sv;
            MATRIX m1;
            MATRIX m2;
            Vector3 cc;

            ((Joint08 *)o->m_3A8.m_04)->m_0C -= lean >> 2;
            Place08(o, in, &a, &s1, &s2, &bb, &sv, &m1, &m2, &cc);
        }
    } else if (o->m_01 != 1) {
        p->m_10C = 0;
        p->m_10D = 0;
    }
}

/* What it took (docs/matching/issue-9-langimg-chunk08.md): abs() (MIPS's
 * abssi2 is one insn, so the /24's constant is scheduled above it), the
 * translation read whole before it's stored (VecLoad08), the animations'
 * two addresses taken before the steering (r1, r2), st * 12 in a local,
 * the clamp's arms on a copy (t), the joint's position read before the
 * offsets are added, the pointer pd, the calls through two inlines (Mat08,
 * Xform08) so &m and &a aren't kept in saved registers, and the angles' z
 * in zz (a short), which the joint's z reuses later: a pseudo live across
 * blocks, so global alloc places it after the block's locals. */
extern "C" {
void func_80022454(Pose *p, PoseObj *o, PoseAnims *an);
void func_800916B0(AnimChan *c, int a, int b, void *p, void *q, void *r, void *s);
Vector3 *func_800997A4(Vector3 *a, Vector3 *b);
Vector3 *func_8009975C(Vector3 *out, Vector3 *v, int k);
void func_800980F4(MATRIX *m);
int func_8006BBC4(AnimChan *c, int dt);
extern int D_800D6100; // the frame's time
}

// A point turned by a matrix and moved by its translation (as Look08)
static inline void Xform08(MATRIX *m, Vector3 *v, Vector3 *r) {
    func_80098768(m, &v->vx, &r->vx);
    func_800997D0(&r->vx, m->t);
}

// The matrix of three angles, through an inline: the matrix's address goes
// to func_80022CD4 straight, not kept for the later uses of &m
static inline void Mat08(MATRIX *m, SVECTOR *s) {
    func_80022CD4(m, s);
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
    u8 *r1;
    u8 *r2;

    k = abs(in->m_110);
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
    zz = (short)st;
    SVecSet08(&ang, in->m_70, in->m_72, zz);
    Mat08(&m, &ang);
    VecZero08((Vector3 *)m.t);
    VecLoad08((Vector3 *)m.t, &in->m_64);
    m2 = m;
    func_800980F4(&m2);
    Xform08(&m2, &p->m_18, &a);
    func_800997A4(&b, &a);
    func_800998D0(&c, &b, &p->m_24);
    {
        Vector3 *pd = &d;
        func_800997A4(&e, &b);
        func_8009975C(pd, &e, p->m_132);
        VecZero(&z);
        Xform08(&m, &z, &e);
        VecCopy(&p->m_18, &e);
        VecCopy(&p->m_24, &b);
    }
    dt = D_800D6100;
    r1 = an->m_1C;
    r2 = an->m_1C + 0x1C;
    if (in->m_59) {
        {
            int u = st * 12;
            p->m_5C = p->m_5C * 3 / 4 + u / 4;
        }
        p->m_5C -= (st - p->m_58) * 6;
    }
    p->m_58 = st;
    {
        int u = p->m_5C;
        int t = u;
        v = u < -0x1000 ? -0x1000 : t <= 0x1000 ? u : 0x1000;
    }
    anim = an->m_54;
    if (v < 0) {
        anim = an->m_8C;
    }
    v = abs(v);
    func_800916B0(&o->m_3A8, v, w, anim, r1, r2, anim);
    o->m_3C4 = &o->m_3A8;
    ((Joint08 *)o->m_3A8.m_04)->m_28_z = st / 12;
    ((Joint08 *)o->m_3A8.m_04)->m_28_y = st / 10;
    q = (JointPos08 *)o->m_3A8.m_10;
    x = q->m_18;
    y = q->m_1A;
    zz = q->m_1C;
    x += d.vx;
    y += d.vy;
    zz += d.vz;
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
        {
            int t = D_800D6100;
            p->m_30 += t;
        }
    } else {
        p->m_D8.m_04 = 0x1000;
        p->m_D8.m_08 = 0x266;
        p->m_30 = 0;
    }
    func_8006BBC4(&p->m_D8, dt);
    func_80091FB4(&o->m_3A8, p->m_D8.m_00, an->m_134, &o->m_3A8);
}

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
 * 45 off (two instructions more), the last three only 56 (from 48). The
 * 0x1AC in a local set before y's multiply: 43 off, 34 aligned (from 45
 * and 37; group 1am, from the permuter's find) */
u32 func_800235F8(Motor *m, int x) {
    int a, b, k, y, c;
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
    c = 0x1AC;
    y += MULSHIFT(b, k, s);
    return (u32)MULSHIFT(y << 12, 0x80000000u / MULSHIFT(a << 12, c, s), s) >> 7;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_08", func_800235F8);
#endif
