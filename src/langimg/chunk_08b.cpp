#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"

/* The game's code built with GCC 2.91.66
 * (docs/matching/issue-9-langimg-chunk08.md). */

extern "C" {
// An animation channel (0x1C bytes)

// A rider's pose state (a RaceEntry's 0x3EC, as chunk_38 passes it)

// What the pose follows (the bike), as chunk_08 reads an entry's m_bike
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

// This chunk's copies of cobjet.h's MatRotationSV and anim.h's PosFromVec (docs/decomp.md,
// "Renaming")
void MatRotationSV_08(MATRIX *a, SVECTOR *v);
void PosFromVec_08(SVECTOR *out, Vector3 *in);
Vector3 *VecPerpY(Vector3 *out, Vector3 *in);
void VecTurnSide(Vector3 *v, int shift, int a, int b);
void VecTurnLimited(Vector3 *v, int shift, int a, int as, int b, int bs);
int VecCrossYShift(Vector3 *a, Vector3 *b, int s);
void PlaneY(Vector3 *v, Vector3 n);
void PlaneY26(Vector3 *v, Vector3 n);
void VecScaleToLength(Vector3 *v, int len, int shift);
}

// What a pose's angles (anim.h's Pose::m_angles) point at, for RiderAnimFromInput: its
// entries (PoseAngles), 10 bits each, the one at 0x28 read unsigned

// What its positions (m_positions) point at: the entries (PosePosition)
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

// A joint's position, as three shorts
struct SVec08 {
    short vx, vy, vz;
};

extern short gSinCosTable[][2]; // sines and cosines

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

extern "C" {}

// The joint's position turned by the bike's angles (without the lean),
// then back by all three
static inline void Place08(RaceEntry *o, PoseInput *in, Vector3 *a, SVECTOR *s1, SVECTOR *s2,
                           Vector3 *bb, SVECTOR *sv, MATRIX *m1, MATRIX *m2, Vector3 *cc) {
    Vector3 *t;
    MATRIX *pm;

    SVecToVec08(a, (SVec08 *)&((JointPos08 *)o->m_pose.m_positions)->m_18);
    SVecSet08(s1, 0, in->m_72, in->m_74);
    SVecSet08(s2, in->m_70, in->m_72, in->m_74);
    MatRotationSV_08(m1, s1);
    t = &in->m_64;
    VecZero08((Vector3 *)m1->t);
    VecLoad08((Vector3 *)m1->t, t);
    MatRotationSV_08(m2, s2);
    pm = m2;
    VecZero08((Vector3 *)m2->t);
    VecLoad08((Vector3 *)m2->t, t);
    MatInvert(pm);
    VecRotate(m1, a, bb);
    VecAdd(bb, (Vector3 *)m1->t);
    VecRotate(pm, bb, cc);
    VecAdd(cc, (Vector3 *)m2->t);
    PosFromVec_08(sv, cc);
    SVecCopy08((SVec08 *)&((JointPos08 *)o->m_pose.m_positions)->m_18, sv);
}

/* The vector turned a quarter about y, in the plane. */
Vector3 *VecPerpY(Vector3 *out, Vector3 *in) {
    int z = in->vz;

    out->vy = 0;
    out->vx = z;
    out->vz = -in->vx;
    return out;
}

void VecTurnSide(Vector3 *v, int shift, int a, int b) {
    Vector3 t;
    int one;

    VecPerpY(&t, v);
    one = 1 << shift;
    VecScaleToLength(&t, one, shift);
    VecMulShift(&t, a << (shift - b), shift);
    VecAdd(v, &t);
    VecScaleToLength(v, one, shift);
}

/* Turns v by up to 0.3 (as 4.12) about y and about its side, each angle
 * clamped and with its own fraction bits; v renormalized if it turned.
 * The first angle is also kept in b, which the test reads. */
void VecTurnLimited(Vector3 *v, int shift, int a, int as, int b, int bs) {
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
        VecPerpY(&t, v);
        VecScaleToLength(&t, 1 << shift, shift);
        VecMulShift(&t, cb << (shift - bs), shift);
        VecAdd(v, &t);
        still = 0;
    }
    if (ca) {
        VecPerpY(&t, v);
        VecCrossShiftCall(&u, &t, v, shift);
        VecScaleToLength(&u, 1 << shift, shift);
        VecMulShift(&u, ca << (shift - as), shift);
        VecAdd(v, &u);
        still = 0;
    }
    if (!still) {
        VecScaleToLength(v, 1 << shift, shift);
    }
}

/* The cross product's y, in fixed point with s fraction bits. */
int VecCrossYShift(Vector3 *a, Vector3 *b, int s) {
    return MULSHIFT(a->vz, b->vx, s) - MULSHIFT(a->vx, b->vz, s);
}

/* v's y on the plane through 0 with normal n, 4.12. */
void PlaneY(Vector3 *v, Vector3 n) {
    int y = 0;

    if (n.vy) {
        int a = MULSHIFT(v->vx, n.vx, 12);

        y = a + MULSHIFT(v->vz, n.vz, 12);
        y = -((y << 12) / n.vy);
    }
    v->vy = y;
}

/* As PlaneY, with 26 fraction bits. */
void PlaneY26(Vector3 *v, Vector3 n) {
    int y = 0;

    if (n.vy) {
        int a = MULSHIFT(v->vx, n.vx, 26);

        y = a + MULSHIFT(v->vz, n.vz, 26);
        y = -MathShlDiv(y, 26, n.vy);
    }
    v->vy = y;
}

/* v scaled to the length len. */
void VecScaleToLength(Vector3 *v, int len, int shift) {
    int l = VecLength64(v);

    if (l) {
        int f = MathShlDiv(len, shift, l);

        v->vx = MULSHIFT(v->vx, f, shift);
        v->vy = MULSHIFT(v->vy, f, shift);
        v->vz = MULSHIFT(v->vz, f, shift);
    }
}

/* The motor's derived constants, from its definition: two moments (m_F4
 * and m_F0, from the lengths at 0xF8 and 0xFC by the mass m_148), halves
 * and tenths of a few others, the wheel's circumference and its inverse
 * (from the radius m_62), the curve's two lines (m_10 to m_1C, through
 * m_2C, m_40 at m_3C and m_38 at m_34); then the gears (MotorSetUpshifts). */
void MotorInit(Motor *m) {
    int mass = m->m_mass;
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
    r = m->m_wheelRadius;
    c = r * 25734;
    m->m_14E = m->m_14C / 2;
    m->m_A0 = m->m_9C * 98 / 10;
    m->m_B4 = m->m_AC / 2;
    m->m_B8 = m->m_B0 / 2;
    m->m_invCircumference = 0x1000000 / (c / 4096);
    m->m_04 = MULSHIFT(0x3243000, r, 12) / 60;
    m->m_08 = m->m_68 * m->m_68 / 4096 * 4 / 3;
    m->m_0C = MULSHIFT(mass, r * r, 12);
    m->m_powerLo = m->m_power0;
    m->m_powerLoSlope = ((m->m_peakPower - m->m_power0) << 12) / m->m_peakRpm;
    m->m_powerHiSlope = (m->m_powerRedline - m->m_peakPower) << 12;
    m->m_powerHiSlope /= m->m_redline - m->m_peakRpm;
    m->m_powerHi = m->m_powerRedline - MULSHIFT(m->m_powerHiSlope, m->m_redline, 12);
    MotorSetUpshifts(m);
}

int MotorWheelForce(Motor *m, int x, int i) {
    return MULSHIFT(x, MULSHIFT(m->m_ratio[i], 0xE66000 / m->m_wheelRadius, 12), 24);
}

/* A motor's torque at x rpm (clamped to the idle): the rpm scaled by the redline, the power
 * curve's low or high segment at it, then divided by the scaled rpm. The first multiply's 12 is a
 * literal; the other three share s, set in both arms of the segment's test: reorg then puts one
 * copy in the test's delay slot, where the original loads its second 12 (group D29). The sum is
 * a variable of its own (z, not y += ...: the original's sum is in the product's register) and
 * the divisor is computed before the last multiply's z << 12. */
u32 MotorTorque(Motor *m, int x) {
    int a, k, y, z;
    register int b asm("$6"); // the copy of a in the original's $a2: a then takes $a3
    int s;

    if (x < m->m_idle) {
        x = m->m_idle;
    }
    {
        // A register of its own: else combine folds the load into the asm as a (mem) operand,
        // and reload loads it into a register the original doesn't use.
        register int rl asm("$8") = m->m_redline;

        a = MULSHIFT(x, rl, 12);
    }
    b = a;
    {
        register int pk asm("$2") = m->m_peakRpm; // the original's $v0 (the slt's output)

        if (b < pk) {
            s = 12;
            k = m->m_powerLoSlope;
            y = m->m_powerLo;
        } else {
            s = 12;
            k = m->m_powerHiSlope;
            y = m->m_powerHi;
        }
    }
    z = y + MULSHIFT(b, k, s);
    {
        register u32 q asm("$6") = MULSHIFT(a << 12, 0x1AC, s); // the original's $a2
        u32 d = 0x80000000u / q;

        return (u32)MULSHIFT(z << 12, d, s) >> 7;
    }
}
