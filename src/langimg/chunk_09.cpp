#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/bike.h"
#include "langimg/strutil.h"
#include "langimg/cobjet.h"
#include "match.h"
#include "langimg/collision.h"
#include "langimg/vtable.h"
#include "psyq.h"
#include "langimg/anim.h"
#include "langimg/racepanel.h"
#include "langimg/camera.h"
#include "langimg/cockpit.h"
#include "langimg/trackvis.h"

/* The bike file (docs/source_files.md), GCC 2.91.66, -G8, split addresses,
 * -fmove-all-movables -fwritable-strings: from VecPerpY (after the rider's
 * animation's deferred inlines) to MatRotationSV_17, its deferred inline.
 * First the vectors and the motor (the old chunk_08b, chunk_08's tail), whose
 * functions go on across the old 8 KB cut (MotorTorque, then MotorSpeedToRpm),
 * then the old chunk_09 to chunk_12, chunk_12b, and chunk_12c to chunk_17's
 * head (docs/matching/issue-9-langimg-chunk08.md, issue-10-langimg-chunk09.md). */

extern "C" {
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
void VecTurnLimited(Vector3 *v, int shift, int a, int as, int b, int bs, int c, int cs);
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
 * The first angle is also kept in b, which the test reads. The bike passes
 * a third angle and its fraction bits (c, cs), unused. */
void VecTurnLimited(Vector3 *v, int shift, int a, int as, int b, int bs, int c, int cs) {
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

/* The old chunk_09, from MotorSpeedToRpm: the motor's last functions, then the bike
 * (CobjetMotoHumain; docs/matching/issue-10-langimg-chunk09.md). */

extern "C" {
int ratan2(long y, long x);
void MotoMatrixFromAngles(CobjetMotoHumain *b);
void MotoFrameStart(CobjetMotoHumain *b);
void MotoUpdateAngles(CobjetMotoHumain *b);
void MotoTurnReset(CobjetMotoHumain *b);
void func_80062FB4(CobjetMotoHumain *b);
void MotoSetForwardSpeed(CobjetMotoHumain *b, int v);
void func_8006BB9C(AnimChan *c, int v);
void MotoReset(CobjetMotoHumain *b);
void MotoPlaceWheels_own(CobjetMotoHumain *b, MotoState *m) asm("MotoPlaceWheels");
void MotoResetSuspension(CobjetMotoHumain *b);
void MotoControlsStep(CobjetMotoHumain *b);
void MotoUpdateAngles(CobjetMotoHumain *b);
void MotoTyreWear(CobjetMotoHumain *b);
// chunk_17's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_17_own(MATRIX *m, SVECTOR *rot) asm("MatRotationSV_17");
// The same, declared void where MotoMatrixFromAngles calls it (as its caller saw it)
void func_80022D20_void(Vector3 *out, Vector3 *in) __asm__("VecPerpY");
void VecCrossShiftCallV(Vector3 *out, Vector3 *a, Vector3 *b,
                        int shift) __asm__("VecCrossShiftCall");
Vector3 *VecPerpY(Vector3 *out, Vector3 *in);
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopy(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecZero(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// chunk_15's MotoSetFrameTime: the speed and its fractions
static inline void SetSpeed09(CobjetMotoHumain *b, short v) {
    b->m_frameMs = v;
    b->m_dt = (b->m_frameMs << 12) / 1000;
    b->m_dt2 = (b->m_frameMs << 13) / 1000;
}

static inline void SetVec(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void SetTrans(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

// A matrix copied three words, two, then three at a time, each word its own
// variable (as chunk_43's MatCopy43: one reused gets other registers)
static inline void MatCopy(MATRIX *d, MATRIX *s) {
    int *q = (int *)s;
    int *p = (int *)d;
    int x0 = q[0];
    int x1 = q[1];
    int x2 = q[2];
    int x3, x4, x5, x6, x7;

    p[0] = x0;
    p[1] = x1;
    p[2] = x2;
    x3 = q[3];
    x4 = q[4];
    p[3] = x3;
    p[4] = x4;
    x5 = q[5];
    x6 = q[6];
    x7 = q[7];
    p[5] = x5;
    p[6] = x6;
    p[7] = x7;
}

static inline void VecCopyF(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void FrameCopy(CollPos *d, CollPos *s) {
    d->m_face = s->m_face;
    d->m_04 = s->m_04;
    VecCopy(&d->m_pos, &s->m_pos);
}

/* The engine speed (of the redline, 4.12) at a road speed x in a gear (0 when stopped). */
int MotorSpeedToRpm(Motor *m, int x, int gear) {
    if (x <= 0) {
        return 0;
    }
    x = MULSHIFT(x, m->m_invCircumference, 12);
    x = MULSHIFT(x, m->m_ratio[gear], 12);
    return x * 60 / m->m_redline;
}

int MotorRpmToSpeed(Motor *m, int x, int gear) {
    int a = x * m->m_redline;
    int b = (m->m_04 << 12) / m->m_ratio[gear];

    return MULSHIFT(a, b, 23);
}

/* Each of the 6 gears' road speed at the redline, 0 for the gears it doesn't have. */
void MotorGearTopSpeeds(Motor *m, int *out) {
    int i;

    for (i = 0; i < 6; i++) {
        int v = 0;

        if (i < m->m_gears) {
            v = MotorRpmToSpeed(m, 0x1000, i);
        }
        out[i] = v;
    }
}

/* The road speeds to shift up at: stepping the speed up, the point where
 * the next gear pulls harder than this one, or where this one reaches the
 * redline (0xFF0 of it at most). The top speed is higher in a mode. */
void MotorSetUpshifts(Motor *m) {
    int top, i, x, prev, g;
    int *p;

    if (m->m_gears < 2 || !m->m_ratio[0]) {
        return;
    }
    top = m->m_topSpeed;
    if (gGameCheats & 4) {
        top += 0xE000;
    }
    for (i = 0; i < 6; i++) {
        m->m_upshift[i] = top;
    }
    prev = 0;
    g = 0;
    x = 0;
    if (x >= top) {
        return;
    }
    /* Set after the first test: that's where the original spills it. */
    p = m->m_upshift;
    for (; x < top; x += 0x4CC) {
        int w = MotorSpeedToRpm(m, x, g);
        int found = 0;
        int at = 0;

        if (w >= 0x1000) {
            found = 1;
            do {
                at = prev;
                if (MotorSpeedToRpm(m, at, g) > 0xFF0) {
                    at = MotorRpmToSpeed(m, 0xFF0, g);
                }
            } while (0);
        } else if (MotorWheelForce(m, MotorTorque(m, w), g) <
                   MotorWheelForce(m, MotorTorque(m, MotorSpeedToRpm(m, x, g + 1)), g + 1)) {
            found = 1;
            at = prev;
        }
        prev = x;
        if (found) {
            *p++ = at;
            if (++g >= m->m_gears - 1) {
                return;
            }
        }
    }
}

/* The run's measures from its speeds (MotorSimAccel's, every dt ms): when it
 * reached each speed and distance (between two steps, at the acceleration),
 * the time spent in the range, and its top speed. The motor isn't read. */
int MotorRunStats(Motor *m, int *spd, int dt, int n, MotorStats *s) {
    int prev = 0;
    int t = 0;
    int dist = 0;
    int prevd = 0;
    int i;

    s->m_speed1Time = 0;
    s->m_speed2Time = 0;
    s->m_dist1Time = 0;
    s->m_dist1Speed = 0;
    s->m_dist2Time = 0;
    s->m_dist2Speed = 0;
    s->m_rangeTime = 0;
    s->m_topSpeedTime = 0;
    s->m_topSpeed = 0;
    for (i = 0; i < n; i++) {
        int v = spd[i];
        int k, mph;

        dist += v * dt / 1000;
        k = SpeedInUnits(v);
        mph = gSpeedUnits;
        if (!s->m_speed1Time && k >= s->m_speed1) {
            int a = (v - prev) * 1000 / dt;
            int to;

            s->m_speed1Time = t;
            if (mph) {
                to = s->m_speed1 * 40960 / 36;
            } else {
                to = s->m_speed1 * 155648 / 85;
            }
            s->m_speed1Time -= (v - to) * 1000 / a;
        }
        if (!s->m_speed2Time && k >= s->m_speed2) {
            int a = (v - prev) * 1000 / dt;
            int to;

            s->m_speed2Time = t;
            if (mph) {
                to = s->m_speed2 * 40960 / 36;
            } else {
                to = s->m_speed2 * 155648 / 85;
            }
            s->m_speed2Time -= (v - to) * 1000 / a;
        }
        if (k >= s->m_rangeLo && k < s->m_rangeHi) {
            s->m_rangeTime += dt;
        }
        if (s->m_dist1Time <= 0 && dist / 4096 >= s->m_dist1) {
            int a = (dist - prevd) * 1000 / dt;

            s->m_dist1Time = t;
            s->m_dist1Speed = v;
            s->m_dist1Time = t - (dist - (s->m_dist1 << 12)) * 1000 / a;
        }
        if (s->m_dist2 && s->m_dist2Time <= 0 && dist / 4096 >= s->m_dist2) {
            int a = (dist - prevd) * 1000 / dt;

            s->m_dist2Time = t;
            s->m_dist2Speed = v;
            s->m_dist2Time = t - (dist - (s->m_dist2 << 12)) * 1000 / a;
        }
        if (s->m_topSpeed < v) {
            s->m_topSpeed = v;
            s->m_topSpeedTime = t;
        }
        t += dt;
        prev = v;
        prevd = dist;
    }
    return 1;
}

/* The speed after each of n steps of dt from a standstill, full throttle
 * and shifting up at the upshift points: the motor's force less the drag
 * (the speed squared) and rolling resistance, over the mass. Returns the
 * last. */
int MotorSimAccel(Motor *m, int *out, int dt, int n) {
    int top = m->m_topSpeed;
    int i, g, rpm, v;

    if (gGameCheats & 4) {
        top += 0xE000;
    }
    i = 0;
    g = 0;
    rpm = 0;
    v = 0;
    for (; i < n; i++) {
        int f = MotorWheelForce(m, MotorTorque(m, rpm), g);
        int d = MULSHIFT(MULSHIFT(v, v, 12), m->m_drag, 12) / 4096 + m->m_rollingResistance;

        v += ((((f - d) * dt) << 12) / 1000) / m->m_mass;
        if (v > top) {
            v = top;
        }
        rpm = MotorSpeedToRpm(m, v, g);
        if (rpm > 0x1000 || v >= m->m_upshift[g]) {
            if (g >= m->m_gears - 1) {
                if (rpm > 0x1000) {
                    rpm = 0x1000;
                    v = MotorRpmToSpeed(m, 0x1000, g);
                }
            } else {
                g++;
                rpm = MotorSpeedToRpm(m, v, g);
            }
        }
        out[i] = v;
    }
    return v;
}

CobjetMotoHumain *MotoHumainInit(CobjetMotoHumain *b) {
    func_80062E40(b);
    b->m_vtable = gMotoHumainVtable;
    func_8006BB70(&b->m_steerChan);
    func_8006BB70(&b->m_49C);
    func_8006BB70(&b->m_4B8);
    func_8006BB70(&b->m_wobble);
    func_8006BB70(&b->m_534);
    func_8001A62C(&b->m_lastFrontColl);
    func_8001A62C(&b->m_lastRearColl);
    b->m_59 = 1;
    b->m_5A = 0;
    b->m_yaw = 0;
    b->m_lastState = new MotoState;
    b->m_state = new MotoState;
    b->m_nextState = new MotoState;
    b->m_motor = 0;
    MotoStateClear(b, b->m_lastState);
    MotoStateClear(b, b->m_state);
    MotoStateClear(b, b->m_nextState);
    b->m_automatic = 1;
    b->m_spinTime = 0;
    b->m_topSpeed = 0xA000;
    b->m_417 = 0;
    b->m_418 = 0;
    b->m_412 = 0;
    b->m_41C = 0;
    b->m_414 = 0;
    b->m_415 = 0;
    b->m_time100 = 0;
    b->m_time400m = 0;
    b->m_speed400m = 0;
    return b;
}

/* The bike's top engine speed (higher in a mode, higher again in race
 * state 7) and gearing from its motor. */
void MotoSetMotor(CobjetMotoHumain *b) {
    Motor *m = b->m_motor;

    b->m_topSpeed = m->m_topSpeed;
    if (gGameCheats & 4) {
        b->m_topSpeed = m->m_topSpeed + 0xE000;
        if (gRace && gRace->m_race->m_10->m_state == 7) {
            b->m_topSpeed = m->m_topSpeed + 0x1E000;
        }
    }
    b->m_58 = b->m_motor->m_24;
    if (b->m_58 == 3) {
        b->m_2B8 = b->m_topSpeed;
    } else {
        b->m_2B8 = MotorRpmToSpeed(b->m_motor, 0x1000, b->m_motor->m_gears - 1);
    }
    b->m_2B8 = b->m_topSpeed;
    b->m_tractionLimit = MULSHIFT(b->m_motor->m_150, b->m_motor->m_mass * 10, 12);
    b->m_gear = 0;
    b->m_2BC = b->m_2BE = b->m_motor->m_idle;
}

void MotoHumainDelete(CobjetMotoHumain *b, int flags) {
    b->m_vtable = gMotoHumainVtable;
    if (b->m_lastState) {
        delete b->m_lastState;
        b->m_lastState = 0;
    }
    if (b->m_state) {
        delete b->m_state;
        b->m_state = 0;
    }
    if (b->m_nextState) {
        delete b->m_nextState;
        b->m_nextState = 0;
    }
    func_8001A63C(&b->m_lastRearColl, 2);
    func_8001A63C(&b->m_lastFrontColl, 2);
    func_80062EEC(b, flags);
}

/* The matrix as an inline function (its locals recomputed), the angles
 * through int parameters, the transform through an inline taking &w, the
 * copies all loads first, VecCrossShiftCall and VecPerpY called through
 * void declarations (as this caller saw them), and VecRotate
 * declared returning its output, as chunk_67 defines it (the last two
 * registers). */
/* The bike's matrix from its three angles (y, then x, then z) and its
 * position: its heading the matrix's z (4.26), its side and up from it. */
// A matrix's translation
static inline long *MatTrans09(MATRIX *m) {
    return m->t;
}

// out = m * v, translation included
static inline void Transform09(MATRIX *m, Vector3 *v, Vector3 *out) {
    VecRotate(m, v, out);
    VecAdd(out, (Vector3 *)m->t);
}

static inline void SetVec09(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// A turn about y by ang into m (its translation cleared)
static inline void RotY09(MATRIX *m, SVECTOR *r, int ang) {
    r->vx = 0;
    r->vy = ang;
    r->vz = 0;
    MatRotationSV_17_own(m, r);
    m->t[0] = m->t[1] = m->t[2] = 0;
}

// A turn about x by ang into m (its translation cleared)
static inline void RotX09(MATRIX *m, SVECTOR *r, int ang) {
    r->vy = 0;
    r->vz = 0;
    r->vx = ang;
    MatRotationSV_17_own(m, r);
    m->t[0] = m->t[1] = m->t[2] = 0;
}

// A turn about z by ang into m (its translation cleared)
static inline void RotZ09(MATRIX *m, SVECTOR *r, int ang) {
    r->vx = 0;
    r->vy = 0;
    r->vz = ang;
    MatRotationSV_17_own(m, r);
    m->t[0] = m->t[1] = m->t[2] = 0;
}

// The bike's matrix from its three angles: an inline function's locals, so
// their addresses are computed anew for each call as in the original
static inline void BikeMatrix09(CobjetMotoHumain *b) {
    MATRIX a, m, my;
    SVECTOR ry;
    MATRIX mx;
    SVECTOR rx;
    MATRIX mz;
    SVECTOR rz;

    RotY09(&my, &ry, b->m_ry);
    RotX09(&mx, &rx, b->m_rx);
    MatMul(&my, &mx, &m);
    VecRotateGte((Vector3 *)mx.t, (Vector3 *)m.t);
    VecAdd((Vector3 *)(MatTrans09(&m)), (Vector3 *)my.t);
    RotZ09(&mz, &rz, -b->m_rz);
    MatMul(&m, &mz, &a);
    VecRotateGte((Vector3 *)mz.t, (Vector3 *)a.t);
    VecAdd((Vector3 *)a.t, (Vector3 *)(MatTrans09(&m)));
    b->m_mat = a;
}

void MotoMatrixFromAngles(CobjetMotoHumain *b) {
    BikeMatrix09(b);
    {
        Vector3 w, u;

        SetVec09(&u, 0, 0, 0x4000000);
        Transform09(&b->m_mat, &u, &w);
        VecCopy(&b->m_330, &w);
        VecCopy(&b->m_33C, &b->m_330);
        VecCopy(&b->m_moveDir, &b->m_33C);
        func_80022D20_void(&u, &b->m_33C);
        VecNegTo(&w, &u);
        VecCrossShiftCallV(&u, &w, &b->m_33C, 26);
        VecCopy(&b->m_348, &u);
        VecSetLength64(&b->m_348, 26);
        VecCopy(&b->m_354, &b->m_330);
    }
}
/* The matrix copy's source and destination swap registers (26 off) */
/* The bike placed at its position: its motions there (in 1/32), still;
 * its matrix, ends and contact points; its angles as 4.12 radians; its
 * model's matrix. */
void MotoPlace(CobjetMotoHumain *b) {
    int x, y, z;

    b->m_F8 = 0;
    VecZero(&b->m_velocity);
    VecCopy(&b->m_2AC, &b->m_velocity);
    b->m_lastKmh = 0;
    b->m_heat = 0x333;
    VecCopy(&b->m_lastPos, &b->m_pos);
    VecCopy(&b->m_state->m_pos, &b->m_pos);
    VecShl(&b->m_state->m_pos, 5);
    VecCopy(&b->m_lastState->m_pos, &b->m_state->m_pos);
    MotoMatrixFromAngles(b);
    MotoTurnReset(b);
    MotoPlaceWheels_own(b, b->m_state);
    VecCopy(&b->m_3C4, &b->m_frontWheel);
    VecCopy(&b->m_3D0, &b->m_rearWheel);
    b->m_rearGroundY = b->m_rearWheel.vy;
    b->m_frontGroundY = b->m_frontWheel.vy;
    VecCopy(&b->m_9C, &b->m_rearWheel);
    VecCopy(&b->m_B4, &b->m_frontWheel);
    VecShr(&b->m_9C, 5);
    VecShr(&b->m_B4, 5);
    MotoResetSuspension(b);
    x = MULSHIFT((int)b->m_rx, 0x6488, 12);
    b->m_pitch = x;
    y = MULSHIFT((int)b->m_ry, 0x6488, 12) << 4;
    b->m_yaw = y;
    z = MULSHIFT((int)b->m_rz, 0x6488, 12);
    b->m_lean = z;
    b->m_3A0 = z;
    b->m_lastYaw = y;
    b->m_3B4 = x;
    b->m_lastFrontColl.m_face = 0;
    b->m_lastRearColl.m_face = 0;
    MatCopy(b->m_34, &b->m_mat);
    SetTrans(b->m_34, &b->m_pos);
}

// m_250 and m_24C cleared before the speed is set (tools/sweep.py swap): with
// them after it, GCC loads the speed's constants early and interleaves the stores.
void MotoReset(CobjetMotoHumain *b) {
    func_80062FB4(b);
    b->m_3FC = 0;
    b->m_slide = 0;
    b->m_yaw = 0;
    b->m_lastYaw = 0;
    b->m_pitch = 0;
    b->m_3B4 = 0;
    b->m_lean = 0;
    b->m_3A0 = 0;
    b->m_torqueBoost = 0x1000;
    b->m_gear = 0;
    b->m_clutchIn = 0;
    b->m_2B8 = b->m_topSpeed;
    if (b->m_motor) {
        b->m_2BC = b->m_2BE = b->m_motor->m_idle;
    }
    b->m_clutch = 2;
    b->m_2D0 = 10000;
    b->m_2D4 = 10000;
    b->m_2D8 = 10000;
    b->m_shift = 0;
    b->m_3F7 = 0;
    b->m_2E2 = 0;
    b->m_2EC = 0;
    b->m_throttle = 0;
    b->m_lastThrottleHeld = 0;
    b->m_lastBraking = 0;
    b->m_lastBoost = 0;
    b->m_brakeTime = 0;
    b->m_airTime = 0;
    b->m_groundTime = 0;
    b->m_438 = 0;
    b->m_43C = 0;
    b->m_411 = 1;
    b->m_28C = 0x1000;
    VecZero(&b->m_moveDir);
    VecZero(&b->m_step);
    VecZero(&b->m_330);
    VecZero(&b->m_33C);
    SetVec(&b->m_348, 0, 0x4000000, 0);
    VecZero(&b->m_354);
    b->m_3A5 = 0;
    b->m_3A8 = 0;
    b->m_3A4 = 0;
    b->m_yawStep = 0;
    b->m_drive = 0;
    b->m_speed = 0;
    VecZero(&b->m_force);
    VecZero(&b->m_drag);
    VecZero(&b->m_pitchTorque);
    VecZero(&b->m_pitchDamping);
    VecZero(&b->m_velocity);
    VecZero(&b->m_2AC);
    MotoSetForwardSpeed(b, 0);
    b->m_fwdSpeedValid = 0;
    b->m_32C = 0;
    SetVec(&b->m_3B8, 0, 0x1000, 0);
    VecZero(&b->m_frontWheel);
    VecZero(&b->m_rearWheel);
    VecZero(&b->m_3C4);
    VecZero(&b->m_3D0);
    VecZero(&b->m_3DC);
    VecZero(&b->m_3E8);
    b->m_rearGroundY = 0;
    b->m_frontGroundY = 0;
    SetSpeed09(b, 50);
    b->m_heat = 0x333;
    b->m_overheated = 0;
    b->m_sinceHit = 10000;
    b->m_2DE = 0;
    b->m_boost = 0;
    b->m_2E0 = 0;
    VecZero(&b->m_354);
    VecZero((Vector3 *)&b->m_pitchRate);
    b->m_3F4 = 1;
    b->m_3F5 = 0;
    SetVec(&b->m_frontNormal, 0, 0x1000, 0);
    SetVec(&b->m_rearNormal, 0, 0x1000, 0);
    b->m_40D = 0;
    b->m_40E = 0;
    b->m_40F = 0;
    b->m_420 = 0;
    b->m_424 = 0;
    b->m_416 = 0;
    b->m_40C = 0;
    b->m_throttleRamp = 0;
    b->m_landingLoss = 0;
    b->m_29A = 0;
    MotoTurnReset(b);
    b->m_444 = 0;
    b->m_448 = 0;
    b->m_44C = 0;
    b->m_450 = 0;
    b->m_454 = 0;
    b->m_458 = 0;
    b->m_528 = 1;
    b->m_529 = 0;
    b->m_52A = 0;
    b->m_530 = 0;
    b->m_52C[0] = 0;
    b->m_52C[1] = 0;
    b->m_52C[2] = 0;
    b->m_52C[3] = 0;
    b->m_550 = 0;
    b->m_554 = 0;
    b->m_55C = 0;
    b->m_558 = 0;
    func_8006BB9C(&b->m_534, 0x1000);
    b->m_43D = 0;
    func_8006BB9C(&b->m_steerChan, 0);
    func_8006BB9C(&b->m_49C, 0);
    b->m_48C = 0;
    b->m_48D = 0;
    b->m_48E = 0;
    b->m_490 = 0;
    b->m_494 = 0;
    b->m_498 = 0;
    b->m_4DC = 0;
    b->m_wobbleTime = 0;
    func_8006BB9C(&b->m_wobble, 0);
    b->m_508 = 0;
    b->m_50C = 0;
    b->m_510 = 0;
    b->m_514 = 0;
    func_8006BB9C(&b->m_4B8, 0);
    b->m_4D4 = 1000;
    b->m_4D8 = 0;
    b->m_4D9 = 0;
    b->m_4DA = 0;
    b->m_410 = 0;
    b->m_518 = 0;
    VecZero(&b->m_51C);
    b->m_2E3 = 0;
    b->m_4DB = 1;
    b->m_43E = 0;
    b->m_52B = 0;
    b->m_tyreGrip = 0;
    b->m_tyreTime = 0;
    b->m_41C = 0;
    b->m_timer100 = 0;
    b->m_done100 = 0;
    b->m_timer400m = 0;
    b->m_distance = 0;
    b->m_done400m = 0;
    b->m_lastKmh = 0;
    MotoStateClear(b, b->m_lastState);
    MotoStateClear(b, b->m_state);
    MotoStateClear(b, b->m_nextState);
}

void MotoStateClear(CobjetMotoHumain *b, MotoState *m) {
    m->m_00 = 0;
    VecZero(&m->m_pos);
    m->m_onGround = 1;
    m->m_frontDown = 1;
    m->m_backDown = 1;
    m->m_backTravel = 0;
    m->m_frontTravel = 0;
}

// The wheels' places on the collision surface kept as the frame starts
void MotoSaveWheelColl(CobjetMotoHumain *b) {
    FrameCopy(&b->m_lastFrontColl, b->m_frontColl);
    FrameCopy(&b->m_lastRearColl, b->m_rearColl);
}

// A matrix's z column, read into locals first
static inline void MatColZ09(Vector3 *v, MATRIX *m) {
    int x = m->m[0][2];
    int y = m->m[1][2];
    int z = m->m[2][2];

    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void SVecSet09(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* The bike's angles from its 4.12 radians; its heading from its matrix,
 * or (on the ground, under way, not turning too far) turned towards its
 * yaw; its side and up from the heading. The matrix columns and the angles
 * through inlines taking pointers and ints, abs() for both absolute values,
 * the turn's subtraction through a local constant (subu), the yaw's
 * difference as -a + b (the loads' order), and VecCrossShiftCall called as
 * void. */
void MotoUpdateAngles(CobjetMotoHumain *b) {
    int d, ad;

    b->m_rx = (b->m_pitch << 12) / 0x6488;
    b->m_ry = (((b->m_yaw >> 4) + b->m_F8) << 12) / 0x6488;
    b->m_rz = (b->m_lean << 12) / 0x6488;
    if (!b->m_58 && !b->m_F8) {
        d = b->m_yaw - b->m_lastYaw;
        ad = abs(d);
        if (ad > 0x3243F) {
            if (d > 0) {
                int k = 0x6487E;

                d -= k;
            } else if (d < 0) {
                d += 0x6487E;
            } else {
                goto same;
            }
            ad = abs(d);
        }
    same:
        if (b->m_spinTime > 500 || b->m_offRoad || b->m_speed < 0x1000 || ad >= 0x3334 ||
            b->m_2E0) {
            MatColZ09(&b->m_330, &b->m_mat);
            VecShl(&b->m_330, 14);
        } else {
            int dx = b->m_pitch - b->m_3B4;
            int r;

            if (dx < -0x4CC) {
                r = -0x4CC;
            } else if (dx <= 0x4CC) {
                r = dx;
            } else {
                r = 0x4CC;
            }
            VecTurnLimited(&b->m_330, 26, r, 12, d, 16, -b->m_lean + b->m_3A0, 12);
        }
        VecCopy(&b->m_33C, &b->m_330);
        if (ad > 0x200) {
            MotoYawFromHeading(b);
        }
    } else {
        MATRIX m;
        struct {
            SVECTOR r;
            Vector3 t;
        } p;

        SVecSet09(&p.r, b->m_rx, b->m_ry, -b->m_rz);
        MatRotationV(&m, &p.r);
        VecZero(&p.t);
        SetTrans(&m, &p.t);
        MatColZ09(&b->m_330, &b->m_mat);
        VecShl(&b->m_330, 14);
        MatColZ09(&b->m_33C, &m);
        VecShl(&b->m_33C, 14);
    }
    if ((u8)(b->m_58 - 1) >= 2) {
        Vector3 w, u;

        VecPerpY(&u, &b->m_33C);
        VecNegTo(&w, &u);
        VecCrossShiftCallV(&u, &w, &b->m_33C, 26);
        VecCopy(&b->m_348, &u);
        VecSetLength64(&b->m_348, 26);
    }
    b->m_3B4 = b->m_pitch;
    b->m_lastYaw = b->m_yaw + (b->m_F8 << 4);
    b->m_3A0 = b->m_lean;
}

/* The bike's heading on the ground as an angle (2pi = 0x6488 << 4); kept
 * when it has turned by more than 64 since, the difference wrapped. */
void MotoYawFromHeading(CobjetMotoHumain *b) {
    Vector3 v = b->m_330;
    int a, d;
    int lim;

    v.vy = 0;
    VecSetLength64(&v, 26);
    VecShr(&v, 14);
    a = MULSHIFT(ratan2(v.vx, v.vz), 0x6488, 12);
    a <<= 4;
    d = (a - b->m_yaw) >> 4;
    lim = 0x3243; // in a local: the original compares with it in a register (slt, not slti)
    if (IABS(d) > lim) {
        if (d > 0) {
            d -= 0x6486;
        } else if (d < 0) {
            d += 0x6486;
        }
    }
    if (IABS(d) >= 0x41) {
        b->m_yaw = a;
        b->m_lastYaw = a;
    }
}

/* The bike's frame: in a mode, the lean (m_418) stepped by the motion's
 * flags 4 and 8 once per press, at low speed; for kind 3 bikes, m_41C set
 * to +-0x2AA by flags 0x20 and 0x10 once per press; the forces cleared,
 * the frame's steps run, m_14C set from flags 4 and 8. */
void MotoFrameStart(CobjetMotoHumain *b) {
    int f;

    if (!(gGameCheats & 8)) {
        b->m_418 = 0;
    }
    if (b->m_speed < 0x1000 && ((f = b->m_state->m_00) & 0xA3) == 0xA2) {
        if (gGameCheats & 8) {
            if (f & 4) {
                if (!b->m_412) {
                    b->m_417 = 1;
                    if (b->m_418 < 0x249) {
                        b->m_418 += 0x80;
                    }
                    b->m_412 = 1;
                }
            } else if (f & 8) {
                if (!b->m_412) {
                    b->m_417 = 1;
                    if (b->m_418 >= -0x248) {
                        b->m_418 -= 0x80;
                    }
                    b->m_412 = 1;
                }
            } else {
                b->m_412 = 0;
            }
            {
                int r;
                int v = b->m_418;

                if (v < -0x2C9) {
                    r = -0x2C9;
                } else if (v <= 0x2C9) {
                    r = v;
                } else {
                    r = 0x2C9;
                }
                b->m_418 = r;
            }
        }
    } else {
        b->m_412 = 0;
        if (b->m_58 == 3) {
            int g = b->m_state->m_00;

            if (g & 0x20) {
                if (!b->m_414) {
                    if (b->m_41C < 0) {
                        b->m_41C = 0;
                    } else if (b->m_41C == 0) {
                        b->m_41C = 0x2AA;
                    }
                }
                b->m_414 = 1;
            } else if (g & 0x10) {
                if (!b->m_414) {
                    if (b->m_41C > 0) {
                        b->m_41C = 0;
                    } else if (b->m_41C == 0) {
                        b->m_41C = -0x2AA;
                    }
                }
                b->m_414 = 1;
            } else {
                b->m_414 = 0;
            }
        }
    }
    VecZero(&b->m_force);
    VecZero(&b->m_drag);
    VecZero(&b->m_pitchTorque);
    VecZero(&b->m_pitchDamping);
    MotoControlsStep(b);
    MotoUpdateAngles(b);
    MotoTyreWear(b);
    {
        u8 v = b->m_5F;

        b->m_5B = 0;
        b->m_5C = 0;
        b->m_5D = 0;
        b->m_5E = 0;
        b->m_5F = 0;
        b->m_60 = v;
    }
    {
        int h = b->m_state->m_00;

        b->m_14C = 0;
        b->m_3F7 = 0;
        if (h & 0xC) {
            b->m_3F7 = 1;
            if (h & 4) {
                b->m_14C = -1;
            } else if (h & 8) {
                b->m_14C = 1;
            }
        }
    }
    MotoSaveWheelColl(b);
}

/* The frame's end: the motions shifted along, the oldest cleared for the
 * next frame and started from the last. */
void MotoFrameEnd(CobjetMotoHumain *b) {
    MotoState *t;

    if (b->m_nextState->m_pos.vy < -0x20000) {
        b->m_nextState->m_pos.vy = -0x20000;
    }
    t = b->m_lastState;
    b->m_lastState = b->m_state;
    b->m_state = b->m_nextState;
    b->m_nextState = t;
    MotoStateClear(b, t);
    VecCopy(&b->m_nextState->m_pos, &b->m_state->m_pos);
    b->m_nextState->m_frontTravel = b->m_state->m_frontTravel;
    b->m_nextState->m_backTravel = b->m_state->m_backTravel;
    VecCopy(&b->m_3DC, &b->m_frontWheel);
    VecCopy(&b->m_3E8, &b->m_rearWheel);
    MotoUpdateObject(b);
}

void MotoGravity(CobjetMotoHumain *b) {
    int d;

    if (b->m_state->m_onGround) {
        int k = -196; /* a mult by a register, not shifts */

        b->m_force.vy += b->m_motor->m_mass * k / 10;
        return;
    }
    d = -b->m_motor->m_A0 * b->m_motor->m_mass / 4096;
    if (b->m_58) {
        int st = gRace->m_race->m_10->m_state;

        /* two tests, not one range test */
        if (st != 6) {
            if (st != 5) {
                if (b->m_410) {
                    d = d * 80 / 100;
                } else {
                    d = d * 112 / 100;
                }
            }
        }
    }
    b->m_force.vy += d;
}

/* The old chunk_10 (docs/source_files.md) */

void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-11-langimg-chunk10.md). */

extern "C" {
// Something placed: its position at 4
struct Placed {
    int m_00;
    Vector3 m_pos;
};

int MotoHitWall(CobjetMotoHumain *b, int front, int back, Vector3 n0, Vector3 n1, Vector3 p0,
                Vector3 p1, int k);
void MotoSpinStep(CobjetMotoHumain *b);
void MotoCrash(CobjetMotoHumain *b, SVECTOR *v);
void MotoCrashedStep(CobjetMotoHumain *b);
void MotoPutBack(CobjetMotoHumain *b);
void MotoPlaceWheels(CobjetMotoHumain *b, Placed *p);
int MotoDriveForce(CobjetMotoHumain *b);
int MotoEngineTorque(CobjetMotoHumain *b, int x);
int MotoEngineSpeedAt(CobjetMotoHumain *b, int x);
int MotoWheelSpeedAt(CobjetMotoHumain *b, int x);
void MotoClutchStep(CobjetMotoHumain *b);
void MotoGearboxStep(CobjetMotoHumain *b);
void MotoLimitDrive(CobjetMotoHumain *b, short *ratio);
void MotoEngineSpeedStep(CobjetMotoHumain *b);
int MotoShiftUp(CobjetMotoHumain *b);
int MotoShiftDown(CobjetMotoHumain *b);
int MotoInNeutral(CobjetMotoHumain *b);
void MotoEngageClutch(CobjetMotoHumain *b);
void MotoMatchEngineSpeed(CobjetMotoHumain *b);
int MotoForwardSpeed_own(CobjetMotoHumain *b, int a) asm("MotoForwardSpeed");
void MotoImpactSpin(CobjetMotoHumain *b, Vector3 *dir, int turn);
int VecCrossYShift(Vector3 *a, Vector3 *b, int s);
void MotoUpdateSpeed(CobjetMotoHumain *b);
void func_800630D8(CobjetMotoHumain *b);
// d = s / k (returns d; declared void as this file saw it)
// VecSubTo (a - b) as this file's original saw it: returning nothing
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
}

static inline void SVecZero(SVECTOR *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

/* Copies a vector, read first */
static inline void VecCopyL(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecCopy_10(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

/* The bike on the ground (chunk_38's contacts): n0/n1 the normals and p0/p1
 * the points of the front and back contacts (each there if front/back),
 * k the bounce. With both, the one nearer the wheel's place in time is
 * kept (returns 1). The speed along the normal is taken off the velocity
 * (and the owner falls, m_187 -3, on a hard landing: k 0xCCC), the speed
 * clamped (to 0x2000 and the top speed, less on a long jump), the wheels'
 * points pushed out of the ground, their middle into m_5D0, the turn
 * stepped (MotoImpactSpin), and 0x5C the landing's strength. */
int MotoHitWall(CobjetMotoHumain *b, int front, int back, Vector3 n0, Vector3 n1, Vector3 p0,
                Vector3 p1, int k) {
    Vector3 n;
    Vector3 a;
    Vector3 v;
    Vector3 d;
    Vector3 e;
    Vector3 f;
    Vector3 g;
    Vector3 h;
    Vector3 i;
    Vector3 j;
    int r = 0;
    u32 behind;
    Vector3 *hd;
    Vector3 *vel;
    int speed;
    int dn;
    int push;
    int l;
    int o;

    VecShr(&n0, 14);
    VecShr(&n1, 14);
    hd = &b->m_330;
    vel = &b->m_velocity;
    behind = (u32)VecDotShift(hd, vel, 26) >> 31;
    speed = b->m_speed;
    if (speed && front && back) {
        int l0;

        VecCopyL(&a, &b->m_3C4);
        VecCopyL(&v, &p0);
        VecShr(&a, 5);
        VecSubToV(&d, &v, &a);
        l0 = MathShlDiv(VecLength(&d), 12, speed);
        VecCopyL(&a, &b->m_3D0);
        VecCopyL(&v, &p1);
        VecShr(&a, 5);
        VecSubToV(&e, &v, &a);
        VecCopyL(&d, &e);
        if (MathShlDiv(VecLength(&d), 12, speed) < l0) {
            front = 0;
        } else {
            back = 0;
        }
        r = 1;
    }
    if (front) {
        VecCopyL(&n, &n0);
    } else if (back) {
        VecCopyL(&n, &n1);
    }
    a = b->m_moveDir;
    VecShr(&a, 14);
    dn = VecDotShift(&a, &n, 12);
    if ((u32)b->m_sinceCrash > 2000) {
        if (b->m_58) {
            int t = VecDotShift(hd, &n, 26) < -0xCCC;

            if (b->m_2E0 || (t && b->m_topSpeed / 2 < speed)) {
                goto fall;
            }
            if (b->m_58 == 1 && b->m_state->m_onGround &&
                -VecDotShift(vel, &n, 17) > b->m_topSpeed / 3) {
                b->m_54->m_187 = -1;
            }
        } else if (b->m_2E0 || (dn < -0x999 && b->m_topSpeed / 3 < speed) ||
                   b->m_topSpeed * 8 / 10 < b->m_speed) {
        fall:
            k = 0xCCC;
            b->m_54->m_187 = -3;
        }
    }
    {
        int sp = b->m_speed;
        int s, t, lim;

        if (!b->m_state->m_onGround) {
            k = 0x199;
        } else if (b->m_58 == 2) {
            k = 0x51;
        }
        if (dn > 0) {
            dn = 0;
        }
        s = k * dn / 4096;
        t = s * sp / 4096;
        lim = 0x2000;
        if (!b->m_58) {
            lim = 0x800;
        }
        if (sp && -lim < t) {
            s = (-lim << 12) / sp;
        }
        d = n;
        VecMulFix(&d, s + dn);
    }
    if (MotoForwardSpeed_own(b, 0) < 0) {
        VecSubToV(&f, &a, &d);
        VecCopyL(&v, &f);
        VecMulFix(&v, b->m_speed);
    } else if (dn < -0xFEB) {
        Vector3 *pf = &f;

        VecMulToK(&g, -b->m_speed, &a);
        VecDivToV(pf, &g, 0x1000);
        VecCopyL(&v, &f);
        VecDiv(&v, 3);
    } else {
        VecSubToV(&f, &a, &d);
        VecCopyL(&v, &f);
        if (VecLength(&v) > 0x1000) {
            VecSetLength(&v, 12);
        }
        VecMulFix(&v, b->m_speed);
    }
    l = VecLength(&v);
    o = l;
    if (b->m_state->m_onGround) {
        int lim;

        if (!b->m_58) {
            lim = 0x11000;
        } else if (b->m_58 == 1) {
            lim = 0xA000;
        } else {
            lim = 0x4000;
        }
        if (l > lim && (u32)b->m_sinceHit > 1000) {
            if (b->m_58 == 1) {
                l = l / 3;
            } else {
                l = l * 2 / 3;
            }
            if (l < lim) {
                l = lim;
            }
        }
    }
    if (l < 0x2000) {
        l = 0x2000;
    } else if (l > b->m_topSpeed) {
        l = b->m_topSpeed;
    }
    if (o != l) {
        VecSetLength(&v, 12);
        VecMulFix(&v, l);
    }
    b->m_speed = l;
    VecCopyL(&b->m_velocity, &v);
    VecShl(vel, 5);
    push = 0;
    if (front) {
        VecCopyL(&f, &b->m_3C4);
        VecCopyL(&h, &p0);
    } else if (back) {
        VecCopyL(&f, &b->m_3D0);
        VecCopyL(&h, &p1);
    }
    VecShr(&f, 5);
    if (speed) {
        VecSubToV(&i, &h, &f);
        push = b->m_dt - MathShlDiv(VecLength(&i), 12, speed);
    }
    if (front) {
        VecCopyL(&b->m_frontWheel, &p0);
        VecShl(&b->m_frontWheel, 5);
    } else if (back) {
        VecCopyL(&b->m_rearWheel, &p1);
        VecShl(&b->m_rearWheel, 5);
    }
    f = b->m_330;
    VecShr(&f, 9);
    VecMulFix(&f, b->m_motor->m_14C);
    if (push <= 0) {
        if (front) {
            VecSubToV(&g, &b->m_frontWheel, &f);
            VecCopyL(&b->m_rearWheel, &g);
            VecAddToV(&h, &b->m_frontWheel, &b->m_rearWheel);
            VecDivToV(&g, &h, 2);
            VecCopyL(&b->m_nextState->m_pos, &g);
        } else if (back) {
            VecAddToV(&g, &b->m_rearWheel, &f);
            VecCopyL(&b->m_frontWheel, &g);
            VecAddToV(&h, &b->m_frontWheel, &b->m_rearWheel);
            VecDivToV(&g, &h, 2);
            VecCopyL(&b->m_nextState->m_pos, &g);
        }
    } else {
        VecCopyL(&g, &v);
        VecShl(&g, 5);
        VecMulFix(&g, push);
        if (front) {
            VecAdd(&b->m_frontWheel, &g);
            VecSubToV(&h, &b->m_frontWheel, &f);
            VecCopyL(&b->m_rearWheel, &h);
            VecAddToV(&j, &b->m_frontWheel, &b->m_rearWheel);
            VecDivToV(&h, &j, 2);
            VecCopyL(&b->m_nextState->m_pos, &h);
        } else if (back) {
            VecAdd(&b->m_rearWheel, &g);
            VecAddToV(&h, &b->m_rearWheel, &f);
            VecCopyL(&b->m_frontWheel, &h);
            VecAddToV(&i, &b->m_frontWheel, &b->m_rearWheel);
            VecDivToV(&h, &i, 2);
            VecCopyL(&b->m_nextState->m_pos, &h);
        }
    }
    if (b->m_F8) {
        b->m_404 = 0;
        b->m_yaw += b->m_F8 * 16;
        b->m_F8 = 0;
    }
    MotoImpactSpin(b, &n, (front && !behind) || (back && behind));
    b->m_sinceHit = 0;
    MotoPlaceWheels(b, (Placed *)b->m_nextState);
    VecCopyL(&b->m_3DC, &b->m_frontWheel);
    VecCopyL(&b->m_3E8, &b->m_rearWheel);
    b->m_5B = 1;
    {
        int c = MULSHIFT(dn, speed, 12) * -255 / 40960;

        if (c > 255) {
            c = 255;
        }
        b->m_5C = c;
    }
    return r;
}

/* After an impact (MotoHitWall, MotoSetHitVelocity): the steering's
 * direction reset to the heading, and with a spin, its side (towards dir,
 * the wall's normal, or across the velocity) and size (at least 400) in
 * m_spin, spent over 1000 ms (MotoSpinStep); the drive wheel's speed and
 * the engine's taken again from the new velocity. */
void MotoImpactSpin(CobjetMotoHumain *b, Vector3 *dir, int turn) {
    Vector3 v;

    if (b->m_58 == 1) {
        v = b->m_velocity;
        VecSetLength(&v, 26);
        VecCopy_10(&b->m_moveDir, &v);
    }
    if (b->m_58 || !dir) {
        VecCopyL(&b->m_turnDir, &b->m_330);
        b->m_turnDir.vy = 0;
        VecSetLength64(&b->m_turnDir, 26);
        b->m_steerRate = 0;
        b->m_470 = 0x1000;
    }
    b->m_steer = 0;
    if (turn) {
        int s;

        if (dir) {
            VecCopy_10(&v, dir);
        } else {
            v.vy = 0;
            v.vx = -b->m_velocity.vz;
            v.vz = b->m_velocity.vx;
            VecSetLength64(&v, 12);
        }
        s = VecDotShift(&b->m_330, &v, 26);
        if (IABS(s) < 400) {
            if (s > 0) {
                s = 400;
            } else {
                s = -400;
            }
        }
        if (dir && VecCrossYShift(&b->m_330, &b->m_velocity, 26) > 0) {
            s = -s;
        }
        if (IABS(b->m_spin) < IABS(s)) {
            b->m_spin = s;
        }
        b->m_spinTime = 1000;
    }
    b->m_fwdSpeedValid = 0;
    b->m_E4 = MotoForwardSpeed_own(b, 0);
    b->m_28C = 0x1000;
    if (b->m_clutchIn == 0x1000) {
        MotoMatchEngineSpeed(b);
    }
}

/* Steps m_sinceHit and m_spinTime and spends the spin left in m_spin (by
 * 2 × m_dt per frame) into m_yaw and m_yawStep. f0 and f2 are
 * unsigned: the original reads the fields again with lhu for them. */
void MotoSpinStep(CobjetMotoHumain *b) {
    int d = 0;
    unsigned short f0 = b->m_spinTime;

    b->m_sinceHit += b->m_frameMs;
    if (b->m_spinTime > 0) {
        unsigned short f2 = b->m_spin;

        if (b->m_spin) {
            int r = (b->m_dt << 13) / 4096;

            if (b->m_spin > 0) {
                if (r < b->m_spin) {
                    d = r << 4;
                    b->m_spin = f2 - r;
                    b->m_yaw += d;
                } else {
                    d = b->m_spin << 4;
                    b->m_spin = 0;
                    b->m_yaw += d;
                }
            } else if (b->m_spin < 0) {
                r = -r;
                if (b->m_spin < r) {
                    d = r << 4;
                    b->m_spin = f2 - r;
                    b->m_yaw += d;
                } else {
                    d = b->m_spin << 4;
                    b->m_spin = 0;
                    b->m_yaw += d;
                }
            }
        }
        if ((short)f0 > 0) {
            b->m_spinTime = f0 - b->m_frameMs;
            if (b->m_spinTime <= 0) {
                b->m_spinTime = 0;
            }
        }
    }
    b->m_yawStep += d;
}

/* The bike crashes (chunk_38, when its entry's m_187 is set): its entry's
 * m_188 starts the fall (chunk_38), with v's angles if given. */
void MotoCrash(CobjetMotoHumain *b, SVECTOR *v) {
    b->m_54->m_188 = 1;
    b->m_3F5 = 1;
    b->m_2E0 = 0;
    SVecZero(&b->m_54->m_304);
    if (v) {
        b->m_54->m_304 = *v;
    }
    b->m_sinceCrash = 0;
    b->m_43E = 0;
}

/* Each frame of its fall (chunk_35, while its entry's m_189 is set): the
 * engine cools, m_130 and m_132 ease down to m_12E, m_134 to 0. */
void MotoCrashedStep(CobjetMotoHumain *b) {
    int v, w;

    if (b->m_heat >= 0x334) {
        b->m_heat -= 0x20;
        if (b->m_heat < 0x333) {
            b->m_heat = 0x333;
        }
    }
    if (b->m_130 > b->m_12E) {
        b->m_130 -= 0x80;
        if (b->m_130 < b->m_12E) {
            b->m_130 = b->m_12E;
        }
    }
    if (b->m_132 > b->m_12E) {
        b->m_132 -= 0x80;
        if (b->m_132 < b->m_12E) {
            b->m_132 = b->m_12E;
        }
    }
    w = b->m_134;
    v = w - w / 16;
    b->m_134 = v;
    if (v > 0) {
        v -= 0x400;
        b->m_134 = v;
        if (v < 0) {
            b->m_134 = 0;
        }
    } else if (v < 0) {
        v += 0x400;
        b->m_134 = v;
        if (v > 0) {
            b->m_134 = 0;
        }
    }
    b->m_43E = 0;
}

/* The bike put back on the track after a fall (chunk_38): placed, at the
 * engine's idle, in neutral, still. */
void MotoPutBack(CobjetMotoHumain *b) {
    b->m_sinceCrash = 0;
    MotoPlace(b);
    MotoUpdateSpeed(b);
    b->m_2BC = b->m_motor->m_idle;
    b->m_gear = 0;
    b->m_clutch = 2;
    b->m_spinTime = 0;
    b->m_spin = 0;
    b->m_3F4 = 1;
    b->m_3F5 = 0;
    b->m_110 = 0;
    b->m_accel = 0;
    func_800630D8(b);
    b->m_40C = 1;
    b->m_drive = 0;
    b->m_torqueBoost = 0x1000;
    b->m_4D9 = 0;
    b->m_4D8 = 0;
    b->m_4DA = 0;
    b->m_52C[0] = 0;
    b->m_52C[1] = 0;
    b->m_52C[2] = 0;
    b->m_52C[3] = 0;
    b->m_54->m_564 = 1;
}

/* The bike's two ends: its position less and plus its heading, scaled to
 * the motor's length. */
void MotoPlaceWheels(CobjetMotoHumain *b, Placed *p) {
    Vector3 v, w;

    v = b->m_330;
    VecShr(&v, 9);
    VecMulFix(&v, b->m_motor->m_14E);
    VecSubToV(&w, &p->m_pos, &v);
    VecCopy_10(&b->m_rearWheel, &w);
    VecAddToV(&w, &p->m_pos, &v);
    VecCopy_10(&b->m_frontWheel, &w);
}

int MotoDriveForce(CobjetMotoHumain *b) {
    return MotorWheelForce(b->m_motor, MotoEngineTorque(b, b->m_2BC), b->m_gear);
}

/* The clamp (docs/matching/issue-11-langimg-chunk10.md): its outer test
 * on r and its inner one on a copy (s), so all three arms go into one
 * temporary and the kept value isn't stored before the test (GCC's
 * "A op B ? A : C" shortcut); the minimum taken into r itself keeps the
 * temporary's copy back into r, which GCSE propagates away when the
 * minimum goes into a variable of its own (one instruction short); the
 * square read from the field twice. */
/* The motor's torque at engine speed x, scaled: by the boost
 * (m_torqueBoost, 4.12; above 1 it eases off towards 1 with the speed), by
 * 1.2 for some motors when m_554 is negative, by 1.05 unless m_automatic,
 * by the throttle (squared for the first motor kind), by 1/8 when
 * m_overheated, and when gGameCheats's bit
 * 2 is set by the engine speed (0.75 of the range and up: 3). */
int MotoEngineTorque(CobjetMotoHumain *b, int x) {
    int t = MotorTorque(b->m_motor, x);
    int c = b->m_torqueBoost;

    if (c != 0x1000) {
        int f;

        if (c > 0x1000) {
            int r = b->m_speed / (b->m_topSpeed / 4096);
            int s = r;

            r = r < 0 ? 0 : s <= 0x1000 ? r : 0x1000;
            r = r < x ? r : x;

            f = MULSHIFT(c - 0x1000, 0x1000 - r, 12) + 0x1000;
        } else {
            f = c;
        }
        t = MULSHIFT(t, f, 12);
    }
    if (b->m_58 && b->m_state->m_onGround && b->m_554 < 0) {
        t = t * 120 / 100;
    }
    if (!b->m_automatic) {
        t = t * 105 / 100;
    }
    if (b->m_throttle < 0x1000) {
        int k;

        if (!b->m_58) {
            k = b->m_throttle * b->m_throttle / 4096;
        } else {
            k = b->m_throttle;
        }
        t = MULSHIFT(t, k, 12);
    }
    if (b->m_overheated) {
        t /= 8;
    }
    if (gGameCheats & 4) {
        t = MULSHIFT(t, x < 0xC00 ? x * 4 : 0x3000, 12);
    }
    return t;
}

int MotoEngineSpeedAt(CobjetMotoHumain *b, int x) {
    return MotorSpeedToRpm(b->m_motor, x, b->m_gear);
}

int MotoWheelSpeedAt(CobjetMotoHumain *b, int x) {
    return MotorRpmToSpeed(b->m_motor, x, b->m_gear);
}

/* The engagement's unsigned copy is taken in the first test ((u = b->m_28E, ...)), which gives the
 * original's two loads in their registers; the first clamp is int compared as shorts, cross-jumped
 * into the last as in the original. */
/* The clutch's engagement (m_28E, 4.12): rising towards the engine's
 * speed, held at 0.2 on the ground at a standstill, or set from the
 * engine speed's ratio to m_2BE when shifting; clamped to 0 to 1. */
void MotoClutchStep(CobjetMotoHumain *b) {
    int e = MotoEngineSpeedAt(b, b->m_E4);
    u16 u;

    if (b->m_28C != 0x1000 && (u = b->m_clutchIn, b->m_clutchIn < 0x1000)) {
        if (b->m_2BC < e) {
            int v = u + b->m_dt * 5;

            b->m_clutchIn = v;
            if ((short)v >= 0) {
                if ((short)v > 0x1000) {
                    v = 0x1000;
                }
            } else {
                v = 0;
            }
            b->m_clutchIn = v;
            return;
        }
        if (b->m_throttleHeld && b->m_clutchIn < 0x333) {
            b->m_clutchIn = u + b->m_dt;
            if (b->m_clutchIn > 0x333) {
                b->m_clutchIn = 0x333;
            }
        }
        return;
    }
    if (b->m_clutch == 2 ||
        (!b->m_throttleHeld && (b->m_2BC <= b->m_motor->m_idle || e < b->m_motor->m_idle))) {
        b->m_clutchIn = 0;
    } else if (e < b->m_2BE) {
        b->m_clutchIn = (e << 12) / b->m_2BE;
        if (b->m_throttleHeld && b->m_clutchIn < 0x800) {
            b->m_clutchIn = 0x800;
        }
    } else {
        b->m_clutchIn = 0x1000;
        b->m_2BE = b->m_motor->m_idle;
    }

    {
        u16 v = b->m_clutchIn;

        if (b->m_clutchIn >= 0) {
            if (b->m_clutchIn > 0x1000) {
                v = 0x1000;
            }
        } else {
            v = 0;
        }
        b->m_clutchIn = v;
    }
}

/* The address m + 0x6C is its own instruction (not folded into the load) only when taken in the
 * test, after m_28C's (rp = m->m_ratio, c > 0). */
/* The engine speed's step: the torque (MotoEngineTorque) over the engine's
 * inertia (more through the clutch and the gear), less a drag when free
 * in the air, by the clutch's slip (m_290); capped on the ground while the
 * wheel turns slower, then added to m_2BC by at most 1 a frame, caught up
 * with the wheel's when engaged, and kept in the motor's range. */
void MotoEngineSpeedStep(CobjetMotoHumain *b) {
    Motor *m = b->m_motor;
    int c = b->m_clutchIn;
    int in = m->m_30;
    int *rp;
    short lo;
    short hi;
    int a;
    int e;
    int d;

    if (c > 0) {
        in += MULSHIFT(MULSHIFT(m->m_44, (m->m_08 << 12) / m->m_ratio[b->m_gear], 12), c, 12);
    }
    if (b->m_state->m_backDown && b->m_28C > 0 && (rp = m->m_ratio, c > 0)) {
        int r;

        /* the byte offset in d, which lives on to the clamp below: a pseudo for
         * global alloc, so rp gets $v0 and the offset $v1 as the original */
        d = b->m_gear << 2;
        r = *(int *)((u8 *)rp + d);
        int q;
        int d2;

        r = MULSHIFT(r, r, 12);
        q = (m->m_0C << 12) / r;
        d2 = MULSHIFT(c * b->m_28C / 4096, q, 12);
        in += d2;
    }
    lo = m->m_idle;
    hi = 0x1000;
    a = MotoEngineTorque(b, b->m_2BC) / in;
    if (!b->m_2E2 && !b->m_throttleHeld) {
        int drag = b->m_2BC * b->m_2BC / 4096 + 0x100;

        a -= drag;
    }
    in = a * b->m_dt;
    e = MotoEngineSpeedAt(b, MotoForwardSpeed_own(b, 0));
    if (b->m_throttleHeld && e < b->m_2BE && b->m_motor->m_idle < b->m_2BE) {
        int q = MULSHIFT(in, 0x1000000 / b->m_dt, 12);

        if (b->m_clutchIn < 0x1000) {
            if (q > 0x3C000) {
                in = b->m_dt * 60;
            }
        } else if (b->m_28C < 0x1000) {
            if (q > 0xA000) {
                in = b->m_dt * 10;
            }
        }
    }
    in = MULSHIFT(in, 0x98C9EB0 / b->m_motor->m_redline, 12);
    in /= 4096;
    if (in < -0x1000) {
        d = -0x1000;
    } else if (in <= 0x1000) {
        d = in;
    } else {
        d = 0x1000;
    }
    b->m_2BC += d;
    if (b->m_2BC + 0x7A < e && b->m_clutchIn == 0x1000 && b->m_28C < 0x1000) {
        b->m_2BC = e;
    }
    {
        u16 x = b->m_2BC;

        b->m_2BC = b->m_2BC < lo ? lo : hi < b->m_2BC ? hi : x;
    }
}

/* The steering asked for, clamped to the top speed (0x118). */
static inline void Steer10(CobjetMotoHumain *b) {
    int v = MotoForwardSpeed_own(b, 0);
    int max = b->m_topSpeed;
    int r;

    b->m_E4 = v;
    if (v < -max) {
        r = -max;
    } else if (v <= max) {
        r = v;
    } else {
        r = max;
    }
    b->m_E4 = r;
}

/* The clutch's states: 1 (engaged: the steering again, when 0x28E is
 * full), 3 and 4 (the gear change done: the shift added to the gear), 2
 * (the shift dropped). The steering is an inline called from both
 * branches: the original has the call's arguments set in each, merged
 * from the jal on. */
void MotoGearboxStep(CobjetMotoHumain *b) {
    int st = b->m_clutch;
    int e;

    if (st == 1) {
        b->m_clutch = 0;
        e = b->m_clutchIn;
        if (e != 0x1000) {
            return;
        }
        if (b->m_28C >= 0x1000) {
            goto done;
        }
        b->m_28C = e;
        Steer10(b);
    } else if ((u32)(st - 3) < 2) {
        b->m_gear += b->m_shift;
        b->m_shift = 0;
        b->m_clutch = 1;
        b->m_2D0 = 0;
        b->m_clutchIn = 0x1000;
        b->m_28C = 0x1000;
        Steer10(b);
    } else {
        goto other;
    }
done:
    MotoMatchEngineSpeed(b);
    return;
other:
    if (st == 2 && b->m_shift) {
        b->m_shift = 0;
    }
}

/* Up a gear, if there's one. */
int MotoShiftUp(CobjetMotoHumain *b) {
    if (b->m_gear + b->m_shift < b->m_motor->m_gears - 1) {
        if ((u32)(b->m_clutch - 3) >= 2) {
            b->m_clutch = 3;
            b->m_2D0 = 0;
            b->m_2D4 = 0;
        }
        b->m_shift++;
        return 1;
    }
    return 0;
}

/* Down a gear, unless that would over-rev the engine; into neutral from
 * first. */
int MotoShiftDown(CobjetMotoHumain *b) {
    int cur = b->m_gear + b->m_shift;

    if (cur > 0) {
        if (!b->m_automatic) {
            int g = cur - 1;

            if (MotorSpeedToRpm(b->m_motor, MotoForwardSpeed_own(b, 0), g) >= 0x1000) {
                return 0;
            }
        }
        if ((u32)(b->m_clutch - 3) >= 2) {
            b->m_clutch = 4;
            b->m_2D0 = 0;
        }
        b->m_shift--;
        return 1;
    }
    if (b->m_gear == 0) {
        b->m_clutch = 2;
        b->m_2D0 = 0;
        return 1;
    }
    return 0;
}

int MotoInNeutral(CobjetMotoHumain *b) {
    return b->m_clutch == 2;
}

void MotoEngageClutch(CobjetMotoHumain *b) {
    b->m_clutch = 1;
    b->m_2D0 = 0;
}

/* The engine speed from the speed asked for, clamped to the motor's range;
 * m_2BE follows it down. */
void MotoMatchEngineSpeed(CobjetMotoHumain *b) {
    b->m_2BC = MotoEngineSpeedAt(b, b->m_E4);
    if (b->m_2BC < b->m_motor->m_idle) {
        b->m_2BC = b->m_motor->m_idle;
    }
    if (b->m_2BC > 0x1000) {
        b->m_2BC = 0x1000;
    }
    if (b->m_2BE > b->m_2BC) {
        b->m_2BE = b->m_2BC;
    }
}

/* x clamped to -l to l */
static inline int Clamp10(int x, int l) {
    int r;

    if (x < -l) {
        r = -l;
    } else if (x <= l) {
        r = x;
    } else {
        r = l;
    }
    return r;
}

/* The drive (m_2C0) cut by the clutch, eased over the limit (m_2C4) and
 * held under it; when it dropped, the ratio kept (4.12, in *ratio) and the
 * engine speed asked for (m_E4) raised by what was cut, else set from the
 * wheel (MotoForwardSpeed), clamped to the top engine speed either way. */
void MotoLimitDrive(CobjetMotoHumain *b, short *ratio) {
    int prev = b->m_drive;

    b->m_2E3 = 0;
    if (b->m_throttleHeld && !b->m_lastThrottleHeld) {
        b->m_2EC = 0;
    }
    if (b->m_clutchIn < 0x1000 && b->m_58 != 2) {
        Motor *m = b->m_motor;
        int f = ((b->m_2BE - m->m_idle) << 12) / (0x1000 - m->m_idle);

        if (f < 0x800) {
            f = f * 2 + 0x1000;
        } else {
            if (f > 0xC00) {
                int t = b->m_2EC += b->m_frameMs;

                if (t > 4000) {
                    f = 0xC00;
                } else if (t > 3000) {
                    f = (f - 0xC00) * (4000 - t) / 1000 + 0xC00;
                } else {
                    b->m_2E3 = 1;
                }
            }
            f = 0x2000 - (f - 0x800) * 4;
            if (f < 0x200) {
                f = 0x200;
            }
        }
        if (f != 0x1000) {
            int v = MULSHIFT(b->m_drive, f, 12);

            b->m_drive = v;
            if (prev < v) {
                prev = v;
            }
        }
    }
    if (!(gGameCheats & 4)) {
        int cur = b->m_drive;
        int lim = b->m_tractionLimit;

        if (lim < cur) {
            Motor *m = b->m_motor;
            int top = lim + m->m_58;

            if (top >= cur) {
                b->m_drive = lim;
            } else {
                b->m_drive = lim - MULSHIFT(m->m_5C, cur - top, 12);
                if (b->m_drive < 1200) {
                    b->m_drive = 1200;
                }
                if (b->m_drive > b->m_tractionLimit) {
                    b->m_drive = b->m_tractionLimit;
                }
            }
        }
    }
    if (b->m_drive < prev) {
        if (prev) {
            *ratio = (b->m_drive << 12) / prev;
        }
        if (*ratio > 0x1000) {
            *ratio = 0x1000;
        }
        if (*ratio < 0) {
            *ratio = 0;
        }
        if (b->m_clutchIn < 0x1000) {
            int e;
            int x;

            b->m_E4 += MULSHIFT((prev - b->m_drive) * b->m_dt, 0x1000000 / b->m_motor->m_44, 12);
            e = MotoWheelSpeedAt(b, 0x1000);
            x = b->m_E4;
            if (e < x) {
                b->m_E4 = e;
                x = e;
            }
            b->m_E4 = Clamp10(x, b->m_topSpeed);
        } else {
            b->m_E4 = MotoWheelSpeedAt(b, b->m_2BC);
        }
    } else {
        int e = MotoForwardSpeed_own(b, 0);

        b->m_E4 = e;
        b->m_E4 = Clamp10(e, b->m_topSpeed);
    }
}

/* The old chunk_11 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-12-langimg-chunk11.md). */

extern "C" {
void MotoAirDrag(CobjetMotoHumain *b);
void MotoControlsStep(CobjetMotoHumain *b);
extern int gGameMode;
extern int D_800D5F30;
void MotoSimpleDrive(CobjetMotoHumain *b, int x, int y);
int MotoForwardSpeed_11(CobjetMotoHumain *b, MotoState *m) asm("MotoForwardSpeed");
int MotoWheelSpeedAt(CobjetMotoHumain *b, int x);
int MotoShiftUp(CobjetMotoHumain *b);
int MotoShiftDown(CobjetMotoHumain *b);
void MotoMatchEngineSpeed(CobjetMotoHumain *b);
void MotoGearbox(CobjetMotoHumain *b);
void PlaneY(Vector3 *v, Vector3 n);
void VecScaleToLength(Vector3 *v, int len, int shift);
void MotoSpeedTimers(CobjetMotoHumain *b);
void *memcpy(void *d, const void *s, unsigned int n);
extern int D_800D4798_la __asm__(
    "D_800D4798"); // the text shown, declared small: its address built at each use
void func_80054744(CModuleMr3 *g, char *s, int t, int i, int a, int c, int d);
char *strcpy(char *d, const char *s);
void MotoDriveStep(CobjetMotoHumain *b, int x, int y);
void MotoGearboxStep(CobjetMotoHumain *b);
void MotoEngineSpeedStep(CobjetMotoHumain *b);
void MotoClutchStep(CobjetMotoHumain *b);
int MotoInNeutral(CobjetMotoHumain *b);
void MotoEngageClutch(CobjetMotoHumain *b);
int MotoDriveForce(CobjetMotoHumain *b);
void MotoLimitDrive(CobjetMotoHumain *b, short *ratio);
void PlaneY26(Vector3 *v, Vector3 n);
int sprintf(char *s, const char *f, ...);
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

/* Copies a vector, read first */
static inline void VecCopyL_11(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecSet(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* The automatic gearbox: the engine speed asked for from the motion (clamped
 * to the top speed while both values at 0x28C are 0x1000), gears changed up
 * or down by the engine speed against the motor's upshift points, or by the
 * motion's flags 0x10 and 0x20 when the bike's automatic flag is off. */
void MotoGearbox(CobjetMotoHumain *b) {
    MotoState *m = b->m_nextState;
    int sp;

    if (!m->m_onGround) {
        return;
    }
    if (b->m_28C == 0x1000) {
        int v = MotoForwardSpeed_11(b, m);
        int top = b->m_topSpeed;
        int r;

        b->m_E4 = v;
        r = v < -top ? -top : v > top ? top : v;
        b->m_E4 = r;
        sp = r;
    } else {
        sp = MotoForwardSpeed_11(b, m);
    }
    if (b->m_58 == 3) {
        int r;

        if (b->m_E4 < 0) {
            b->m_2BC = 0;
            return;
        }
        {
            int q = (b->m_E4 << 12) / b->m_topSpeed;
            short h;

            b->m_2BC = q;
            h = q;
            if (h >= 0) {
                r = q;
                if (h > 0x1000) {
                    r = 0x1000;
                }
            } else {
                r = 0;
            }
        }
        b->m_2BC = r;
        return;
    }
    if (!b->m_throttleHeld || b->m_clutchIn == 0x1000 || b->m_motor->m_upshift[b->m_gear] < sp) {
        if (b->m_motor->m_upshift[b->m_gear] < sp && b->m_clutchIn != 0x1000) {
            b->m_clutchIn = 0x1000;
            b->m_2BE = b->m_motor->m_idle;
        }
        if (*(int *)&b->m_28C == 0x10001000) {
            MotoMatchEngineSpeed(b);
            if (b->m_2BE > b->m_2BC) {
                b->m_2BE = b->m_2BC;
            }
        }
    }
    if (b->m_automatic) {
        if (m->m_onGround) {
            if (b->m_28C == 0x1000 && b->m_throttleHeld &&
                b->m_motor->m_upshift[b->m_gear + b->m_shift] < sp) {
                MotoShiftUp(b);
            }
            if (!b->m_510 || b->m_groundTime > 400) {
                if (b->m_throttleHeld && b->m_2D4 > 1000) {
                    while (b->m_gear + b->m_shift > 0 &&
                           sp < b->m_motor->m_upshift[b->m_gear + b->m_shift - 1]) {
                        MotoShiftDown(b);
                    }
                } else if (!b->m_throttleHeld) {
                    if ((b->m_gear + b->m_shift > 0 &&
                         sp < b->m_motor->m_upshift[(b->m_gear - 1) + b->m_shift]) ||
                        b->m_2BC < 0x333 || sp < 0x2000) {
                        MotoShiftDown(b);
                    }
                }
            }
        }
    } else {
        MotoState *a = b->m_state;

        if ((a->m_00 & 0x10) && !(b->m_lastState->m_00 & 0x10)) {
            if (b->m_2D8 > 50) {
                MotoShiftUp(b);
            }
            b->m_2D8 = 0;
        } else if ((b->m_state->m_00 & 0x20) && !(b->m_lastState->m_00 & 0x20)) {
            if (b->m_2D8 > 50) {
                MotoShiftDown(b);
            }
            b->m_2D8 = 0;
        } else {
            b->m_2D8 += b->m_frameMs;
        }
    }
    if (b->m_2BC > 0x1000) {
        b->m_2BC = 0x1000;
        b->m_E4 = MotoWheelSpeedAt(b, 0x1000);
    }
    if (b->m_2BC < b->m_motor->m_idle) {
        b->m_2BC = b->m_motor->m_idle;
    }
}

/* The speed and distance timers: the time to 100 km/h (or 60 mph) and the
 * time over the distance at 0x18FFFF, each shown once. */
// The second store to 0x5AC through a volatile: the original keeps both (the frame's time
// added, then the excess taken off), where GCC's flow pass drops the first as dead.
void MotoSpeedTimers(CobjetMotoHumain *b) {
    int v, top, km;

    if (b->m_58) {
        return;
    }
    v = MotoForwardSpeed_11(b, 0) * 36 / 10;
    top = 0x64000;
    km = !gSpeedUnits;
    if (km) {
        top = 0x608F5;
    }
    if (v < 0x19A) {
        b->m_timer100 = 0;
        b->m_done100 = 0;
        b->m_timer400m = 0;
        b->m_distance = 0;
        b->m_done400m = 0;
    } else {
        if (!b->m_throttleHeld || b->m_offRoad) {
            b->m_done100 = 1;
            b->m_done400m = 1;
        }
        if (v < top) {
            if (!b->m_done100) {
                b->m_timer100 += b->m_frameMs;
            }
        } else if (!b->m_done100) {
            int over = v - top;
            int rate = (v - b->m_lastKmh) * 1000 / b->m_frameMs;
            int t;

            b->m_done100 = 1;
            b->m_timer100 += b->m_frameMs;
            t = b->m_timer100 - over * 1000 / rate;
            *(volatile int *)&b->m_timer100 = t;
            b->m_time100 = t;
            if (gRace && !gRace->m_304) {
                char buf[0x20];
                signed char num[0x10];

                if (km) {
                    memcpy(buf, "0}60 |   ", 10);
                } else {
                    memcpy(buf, "0}100{   ", 10);
                }
                if (TimeToStr((char *)num, t, 4)) {
                    signed char *n = num;

                    if ((n[0] == '0' || n[0] == ' ') && n[1] == '0') {
                        n = &num[3];
                    }
                    strcpy(&buf[9], (char *)n);
                    if (gRace && b->m_54->m_43 != -1) {
                        func_80054744(gRace, buf, 4000, b->m_54->m_43, 1, 0xFFFF00, -1);
                    }
                }
            }
        }
        if (!b->m_done400m) {
            Vector3 d;
            int l;

            VecSubTo(&d, &b->m_state->m_pos, &b->m_lastState->m_pos);
            VecShr(&d, 5);
            l = VecLength64(&d);
            if (!b->m_done400m) {
                b->m_distance += l;
            }
        }
        if (b->m_distance <= 0x18FFFF) {
            b->m_timer400m += b->m_frameMs;
        } else if (!b->m_done400m) {
            int sp = MotoForwardSpeed_11(b, 0);
            int t = b->m_timer400m;

            b->m_speed400m = sp;
            b->m_done400m = 1;
            b->m_time400m = t;
            if ((u8)b->m_58 < 2 && gRace && !gRace->m_304) {
                sprintf((char *)&D_800D4798_la, "400m DA: %ds%02d  %dkm/h", t / 1000, t % 1000 / 10,
                        sp * 36 / 40960);
                if (gRace && b->m_54->m_43 != -1) {
                    func_80054744(gRace, (char *)&D_800D4798_la, 4000, b->m_54->m_43, 1, 0xFFFF00,
                                  -1);
                }
            }
        }
    }
    b->m_lastKmh = v;
}

/* The frame's controls from the state's buttons: the throttle held, the
 * brakes, and the boost (0x80, with the throttle; not when the engine is
 * hot, 0xCCD, nor off the ground). Then the engine's heat (0x333 to
 * 0x1000): raised by the boost (faster for some motors) and by revs near
 * the redline, by less with the cheats or in some modes, lowered with
 * time (faster in a slipstream); at 0x1000 it overheats (MotoEngineTorque
 * cuts the torque) until it is under 0xCCC again. */
void MotoControlsStep(CobjetMotoHumain *b) {
    int d;

    b->m_lastThrottleHeld = b->m_throttleHeld;
    b->m_lastBraking = b->m_braking;
    b->m_lastBoost = b->m_boost;
    if ((b->m_state->m_00 & 3) == 1) {
        if (!b->m_throttleHeld && !b->m_clutchIn) {
            b->m_2BE = b->m_2BC;
        }
        b->m_throttleHeld = 1;
    } else {
        b->m_throttleHeld = 0;
    }
    b->m_148 = b->m_throttleHeld;
    if (b->m_state->m_00 & 2) {
        b->m_braking = 1;
        b->m_brakeTime += b->m_frameMs;
    } else {
        b->m_braking = 0;
        b->m_brakeTime = 0;
    }
    b->m_boost = b->m_state->m_bytes[0] >> 7;
    if ((b->m_state->m_00 & 3) != 1) {
        b->m_boost = 0;
    }
    d = 0;
    if (b->m_boost && b->m_heat >= 0xCCD) {
        b->m_boost = 0;
    }
    if (b->m_58 != 3) {
        int st = gRace->m_race->m_10->m_state;

        if (st != 6) {
            if (b->m_boost) {
                if (!b->m_43E) {
                    if (b->m_58) {
                        d = b->m_frameMs * 3 / 2;
                    } else if (st == 7) {
                        d = b->m_frameMs * 2 / 3;
                    } else {
                        d = b->m_frameMs;
                    }
                }
            } else if ((b->m_speed < 0x1000 ||
                        (b->m_throttleHeld && b->m_gear >= b->m_motor->m_gears - 2)) &&
                       b->m_2BC >= 0xCCD) {
                int t = 0x1000 - ((0x1000 - b->m_2BC) << 12) / 0x334;

                t = t * t / 4096;
                if (t > 0x800) {
                    t = 0x800;
                }
                d = t * b->m_frameMs / 4096;
            } else if (b->m_2BC >= 0xFE8) {
                d = b->m_frameMs;
            }
            if (gGameCheats & 4) {
                d = d * 7 / 10;
            } else if (gGameMode == 1) {
                d = d * 9 / 10;
            } else if (!D_800D5F30 || gGameMode == 4) {
                d = d * 8 / 10;
            }
            b->m_heat += d;
        }
    }
    if (b->m_43E) {
        b->m_heat -= b->m_frameMs;
    } else if (b->m_throttleHeld) {
        b->m_heat -= b->m_frameMs / 4;
    } else {
        b->m_heat -= b->m_frameMs / 2;
    }
    if (b->m_heat >= 0xCCD) {
        b->m_boost = 0;
    }
    if (b->m_heat >= 0x1000) {
        b->m_overheated = 1;
    } else if (b->m_heat < 0xCCC) {
        b->m_overheated = 0;
    }
    {
        int v = b->m_heat;
        int r;

        if (v < 0x333) {
            r = 0x333;
        } else if (v <= 0x1000) {
            r = v;
        } else {
            r = 0x1000;
        }
        b->m_heat = r;
    }
    if (b->m_boost) {
        if (!b->m_state->m_frontDown) {
            b->m_2E0 = 1;
        }
    } else if (b->m_state->m_frontDown) {
        b->m_2E0 = 0;
    }
    if (!b->m_lastState->m_onGround) {
        b->m_boost = 0;
        b->m_2E0 = 0;
    }
    if (!b->m_boost && b->m_58 == 3) {
        b->m_2DE = b->m_state->m_bytes[0] >> 7;
    }
    if (b->m_braking && b->m_speed < 0x200) {
        b->m_40C = 1;
    } else if (b->m_throttleHeld) {
        b->m_40C = 0;
    }
    if (b->m_58 == 3) {
        b->m_40C = 0;
    }
}

/* The bike's engine and drive for a frame (kind 3 elsewhere): the timers
 * stepped, the wheelie flag (0x2E2) and its ramp (0x3F8, scaling the
 * throttle's rise), the throttle (0x428) towards its target (x the
 * stick's -127..127 when y is set), the engine speed raised while on the
 * ground, the gearbox (MotoEngineSpeedStep); then on the ground or in a jump, the
 * speed asked for (0xE4, clamped) and the engine's drag added to 0x308 by
 * the motor's kind, or with the throttle open the drive force into m_force
 * and a drag by the speed; last 0x28C eased towards the gear ratio. */
void MotoDriveStep(CobjetMotoHumain *b, int x, int y) {
    short ratio;
    int k;
    int t;
    int up;
    int f;

    if (gGameCheats & 0x10) {
        MotoSpeedTimers(b);
    }
    if (b->m_58 == 3) {
        MotoSimpleDrive(b, x, y);
        return;
    }
    b->m_2D0 += b->m_frameMs;
    b->m_2D4 += b->m_frameMs;
    MotoGearboxStep(b);
    if (b->m_throttleHeld && !b->m_lastThrottleHeld && !b->m_clutchIn) {
        b->m_2BE = b->m_2BC;
    }
    ratio = 0x1000;
    b->m_2B8 = b->m_topSpeed;
    if (b->m_state->m_00 & 1 && b->m_braking) {
        if (!(b->m_lastState->m_00 & 1) && b->m_lastBraking && !b->m_clutchIn) {
            b->m_2E2 = 1;
        }
    } else {
        b->m_2E2 = 0;
    }
    k = 0x8000;
    if (!y) {
        if (b->m_2E2 || b->m_boost) {
            if (b->m_58 == 2) {
                b->m_throttleRamp = 300;
            } else {
                b->m_throttleRamp += b->m_frameMs * 6;
            }
            if (b->m_throttleRamp > 300) {
                b->m_throttleRamp = 300;
            }
        } else if (b->m_throttleHeld) {
            if (b->m_58 == 1 && b->m_4D9) {
                b->m_throttleRamp = 300;
            } else if (b->m_58 == 2) {
                b->m_throttleRamp += b->m_frameMs * 16;
            } else {
                b->m_throttleRamp += b->m_frameMs;
            }
            if (b->m_throttleRamp > 300) {
                b->m_throttleRamp = 300;
            }
        } else {
            b->m_throttleRamp -= b->m_frameMs;
            if (b->m_throttleRamp < 0) {
                b->m_throttleRamp = 0;
            }
        }
        if (b->m_throttleRamp <= 300) {
            k = b->m_throttleRamp * 0x8000 / 300;
        }
    }
    t = 0;
    if (b->m_throttleHeld || b->m_2E2) {
        t = 0x1000;
        if (y) {
            t = (x << 12) / 127;
        }
        b->m_torqueBoost = 0x1000;
        if (b->m_boost && b->m_heat < 0xCCC) {
            int g = 0x2000;

            if (gRace->m_race->m_10->m_state == 7) {
                g = 0xB000;
            }
            b->m_torqueBoost = g;
            if (b->m_clutchIn < 0x1000 && b->m_58 != 2 && g > 0x1000) {
                b->m_torqueBoost = ((g - 0x1000) >> 1) + 0x1000;
            }
            t = 0x1000;
        }
    }
    if (b->m_throttle < t) {
        if (b->m_2E2) {
            b->m_throttle = t;
        } else {
            b->m_throttle += b->m_dt * k / 4096;
            if (b->m_throttle > t) {
                b->m_throttle = t;
            }
        }
    } else if (b->m_throttle > t) {
        b->m_throttle -= b->m_dt * 4;
        if (b->m_throttle < t) {
            b->m_throttle = t;
        }
    }
    up = 0;
    if (b->m_throttleHeld && b->m_clutchIn < 0x1000 && (b->m_58 == 0 || b->m_58 == 2)) {
        int w = 0x800;

        if (y) {
            w = b->m_motor->m_idle + (0x800 - b->m_motor->m_idle) * x / 127;
        }
        if (b->m_2BC < w) {
            up = 1;
            b->m_2BC += (w - b->m_2BC) / 16;
            b->m_2BE = b->m_2BC;
        }
    }
    if (!up &&
        (!b->m_clutchIn || b->m_28C < 0x1000 || (b->m_clutchIn < 0x1000 && !b->m_throttleHeld))) {
        MotoEngineSpeedStep(b);
        if (b->m_2BE > b->m_2BC) {
            b->m_2BE = b->m_2BC;
        }
        if (b->m_2E2) {
            b->m_148 = 1;
        }
    }
    MotoClutchStep(b);
    if (b->m_braking || b->m_40C) {
        int s = MotoForwardSpeed_11(b, 0);

        b->m_E4 = s;
        b->m_E4 = b->m_E4 < -b->m_topSpeed  ? -b->m_topSpeed
                  : b->m_E4 > b->m_topSpeed ? b->m_topSpeed
                                            : b->m_E4;
        b->m_28C = 0x1000;
        if (b->m_state->m_onGround) {
            int kind = b->m_58;

            if (kind) {
                if (b->m_state->m_frontDown) {
                    if (b->m_40C) {
                        f = b->m_motor->m_154;
                        if (f < b->m_motor->m_158) {
                            f = b->m_motor->m_158;
                        }
                    } else {
                        int r = b->m_speed / (b->m_topSpeed / 4096);

                        if (r > 0x1000) {
                            r = 0x1000;
                        }
                        if (kind == 1) {
                            r = MULSHIFT(r, r, 12);
                        }
                        f = MULSHIFT(b->m_motor->m_154 - b->m_motor->m_158, r, 12);
                        f += b->m_motor->m_158;
                        if (kind == 1 && b->m_brakeTime < 400) {
                            f = f * b->m_brakeTime / 400;
                        }
                    }
                } else {
                    f = b->m_motor->m_158;
                }
            } else {
                int sp = b->m_speed;
                Motor *mo = b->m_motor;
                int hi = mo->m_154;
                int lo = mo->m_158;
                int r, s4, g;

                if (sp <= 0x1F000) {
                    t = 0;
                } else {
                    t = (sp - 0x1E000) / (b->m_topSpeed / 4096 - 30);
                }
                t = t < 0 ? 0 : t > 0x1000 ? 0x1000 : t;
                f = MULSHIFT(hi - lo, t, 12);
                f += lo;
                if (b->m_offRoad & 2) {
                    f = MULSHIFT(f, 0x4CC, 12);
                }
                if (b->m_brakeTime > 400) {
                    s4 = 0x1000;
                } else {
                    s4 = MULSHIFT(0x333, (b->m_brakeTime << 12) / 400, 12) + 0x1000;
                }
                if (b->m_58) {
                    Vector3 n;
                    Vector3 w;

                    n = b->m_velocity;
                    VecShr(&n, 5);
                    VecSetLength(&n, 12);
                    VecCopyL_11(&w, &b->m_turnDir);
                    VecShr(&w, 14);
                    w.vy = 0;
                    VecSetLength(&w, 12);
                    g = VecDotShift(&w, &n, 12);
                    g = g >= 0 ? g : -g;
                    g = MULSHIFT(g, b->m_motor->m_140, 12);
                } else {
                    int v;

                    g = b->m_yawStep >> 4;
                    g = MULSHIFT(g, mo->m_140, 12);
                    r = sp * 2 / (b->m_topSpeed / 4096);
                    r = r < 0 ? 0 : r > 0x1000 ? 0x1000 : r;
                    g = g * r / 4096;
                    v = g >= 0 ? g : -g;
                    g = 0x1000 - v;
                }
                if (g > 0x1000) {
                    g = 0x1000;
                }
                if (g < 0) {
                    g = 0;
                }
                s4 = MULSHIFT(s4, g, 12);
                f = MULSHIFT(f, s4, 12);
            }
            if (y && x) {
                int m = ((x << 12) / -127 - 0x800) * 2;

                if (m < 0) {
                    m = 0;
                }
                f = MULSHIFT(f, m, 12);
            }
            b->m_drag.vz += f;
        }
    } else {
        int flag = 0;

        if (b->m_throttle > 0) {
            int s;

            if (MotoInNeutral(b)) {
                MotoEngageClutch(b);
            }
            s = MotoWheelSpeedAt(b, 0x1000);
            b->m_2B8 = s;
            if (b->m_topSpeed < s) {
                b->m_2B8 = b->m_topSpeed;
            }
            b->m_drive = MotoDriveForce(b);
            if (b->m_overheated) {
                b->m_throttleHeld = 0;
                b->m_148 = 0;
            }
            MotoLimitDrive(b, &ratio);
            if ((u32)b->m_sinceHit < 4000) {
                if ((u32)b->m_sinceHit < 2000) {
                    b->m_drive = b->m_drive / 2;
                } else {
                    b->m_drive -= b->m_drive / 2 * ((u32)b->m_sinceHit - 2000) / 2000;
                }
            } else if (b->m_58 == 1 && b->m_4D9) {
                b->m_drive = (IABS(b->m_slide) + 0x1000) * b->m_drive / 4096;
            }
            if (b->m_state->m_onGround) {
                Vector3 n;
                Vector3 u;

                n = b->m_330;
                u = b->m_rearNormal;
                if (b->m_40F) {
                    Vector3 z;

                    VecSet(&z, 0, 0x1000, 0);
                    VecCopyL_11(&u, &z);
                }
                VecShl(&u, 14);
                PlaneY26(&n, u);
                VecScaleToLength(&n, b->m_drive, 26);
                VecAdd(&b->m_force, &n);
            }
        }
        int d = 0;

        if (!b->m_throttle || y || flag) {
            if (b->m_state->m_onGround) {
                int m = 1000;
                int c = 200;

                if (b->m_58 == 2) {
                    m = 300;
                    c = 50;
                } else if (b->m_58) {
                    m = 600;
                    c = 100;
                }
                d = m * b->m_speed / b->m_topSpeed + c;
            }
        }
        if (y) {
            d = d * (127 - x * 3 / 2) / 127;
            if (d < 0) {
                d = 0;
            }
        }
        b->m_drag.vz = d;
    }
    if (!b->m_state->m_onGround) {
        b->m_2B8 = b->m_topSpeed;
    }
    {
        volatile int unused; // the frame's last 8 bytes
        short r = ratio;
        short c = b->m_28C;
        int d = MULSHIFT(0x800, r - c, 12);
        int lo = 0;
        int hi = 0x1000;

        if (IABS(d) < 0xCC) {
            if (c < r) {
                d = 0xCC;
                hi = r;
            } else if (r < c) {
                d = -0xCC;
                lo = r;
            } else {
                d = 0;
            }
        }
        b->m_28C += d;
        b->m_28C = b->m_28C < lo ? lo : b->m_28C > hi ? hi : b->m_28C;
    }
}

static inline void VecCopy_11(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

/* MotoDriveStep for the third motor kind (m_58 == 3), without the gearbox
 * or the torque curve: the brakes into the drag, or the drive force (the
 * motor's m_4C with the throttle, m_50 with the boost) along the heading
 * on the ground's plane, less as the speed nears the top. */
void MotoSimpleDrive(CobjetMotoHumain *b, int x, int y) {
    int f = 0;
    Vector3 dir, n;

    if (!b->m_braking && b->m_throttleHeld) {
        if (b->m_state->m_backDown) {
            // Two statements: a single f = 1 here becomes f = (m_18 != 0),
            // an sltu, where the original keeps the branch
            f--;
            f += 2;
        }
    } else {
        f = 1;
    }
    if (b->m_state->m_onGround) {
        int v = MotoForwardSpeed_11(b, 0);
        int max = b->m_topSpeed;
        int r;

        b->m_E4 = v;
        if (v < -max) {
            r = -max;
        } else if (v <= max) {
            r = v;
        } else {
            r = max;
        }
        b->m_E4 = r;
    }
    b->m_drive = 0;
    if (!b->m_state->m_onGround || !f) {
        return;
    }
    if ((b->m_40C || (b->m_state->m_00 & 2)) && !(*(int *)b->m_52C & 0xFFFF0000)) {
        Motor *m = b->m_motor;
        int v = m->m_154;

        if (b->m_40C) {
            int lo = m->m_158;

            if (v < lo) {
                v = lo;
            }
        } else {
            int k = (b->m_speed << 12) / b->m_topSpeed;
            int lo = m->m_158;

            v = MULSHIFT(v - lo, k, 12);
            v += lo;
        }
        b->m_drag.vz += v;
        return;
    }
    if (b->m_boost) {
        f = b->m_motor->m_50;
    } else if (b->m_state->m_00 & 1) {
        f = b->m_motor->m_4C;
        if (y) {
            f = f * x / 127;
        }
    } else {
        if (!b->m_52C[2]) {
            return;
        }
        f = 600;
        if (b->m_state->m_00 & 2) {
            b->m_pitchTorque.vx += 3000;
        }
    }
    dir = b->m_330;
    if (b->m_state->m_backDown) {
        VecCopy_11(&n, &b->m_rearNormal);
    } else if (b->m_state->m_frontDown) {
        VecCopy_11(&n, &b->m_frontNormal);
    }
    VecShr(&dir, 14);
    PlaneY(&dir, n);
    {
        int r = MULSHIFT(b->m_speed / (b->m_topSpeed / 4096), 0xCCC, 12);
        int g;

        b->m_drive = g = MULSHIFT(f, 0x1000 - r, 12);
        VecScaleToLength(&dir, g, 12);
    }
    VecAdd(&b->m_force, &dir);
}

/* Drag: the speed squared times the motor's drag (5/3 of it in a mode),
 * less while m_43E counts down; a fixed one in one case. */
void MotoAirDrag(CobjetMotoHumain *b) {
    if (b->m_speed > 0x1000) {
        int k = b->m_motor->m_drag;
        int d;

        if (gGameCheats & 4) {
            k = k * 5 / 3;
        }
        d = MULSHIFT(MULSHIFT(b->m_speed, b->m_speed, 12), k, 12) / 4096;
        if (d) {
            if (b->m_43E && b->m_boost) {
                d = d * ((0x1000 - b->m_43E) * 2 / 3 + 0x555) / 4096;
            }
            if (!b->m_state->m_onGround && b->m_410) {
                d = MULSHIFT(MULSHIFT(b->m_speed, b->m_speed, 12), 0x5000, 12) / 4096;
            }
        }
        b->m_drag.vz += d;
    }
    if (b->m_43E) {
        b->m_43E -= b->m_frameMs;
        if (b->m_43E < 0) {
            b->m_43E = 0;
        }
    }
}

/* The old chunk_12 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-13-langimg-chunk12.md). */

extern "C" {
void MotoSlipstream(CobjetMotoHumain *b, CobjetMotoHumain *o, int again);
int abs(int x);
void MotoMove(CobjetMotoHumain *b);
extern int gGameMode;
extern int D_800D5F30;
void MotoResetSuspension(CobjetMotoHumain *b);
// VecSubTo (a - b) as this file's original saw it: returning nothing.
// The definition (chunk_68) returns d; declared so, MotoMove's last
// copy gets its registers swapped.
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void VecPerpY_12(Vector3 *out, Vector3 *in) asm(
    "VecPerpY"); // returns out (chunk_08), declared void as this file saw it
void VecScaleToLength(Vector3 *v, int len, int shift);
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF_12(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyL_12(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The slipstream: b behind o (ahead along o's heading, within its width)
 * builds up m_43E, which lowers the air's drag (MotoAirDrag); checked the
 * other way round too, once. */
void MotoSlipstream(CobjetMotoHumain *b, CobjetMotoHumain *o, int again) {
    Vector3 d, h, p;
    int s, t;

    if (b->m_52B || b->m_54->m_189 || b->m_58 || b->m_speed <= 0x1000) {
        return;
    }
    VecSubTo(&d, &o->m_pos, &b->m_pos);
    h = o->m_11C;
    h.vy = 0;
    VecSetLength(&h, 12);
    s = VecDotShift(&h, &d, 12);
    if (s < 0) {
        if (o->m_59 && again) {
            MotoSlipstream(o, b, 0);
        }
        return;
    }
    p.vx = h.vz;
    p.vy = 0;
    p.vz = -h.vx;
    t = abs(VecDotShift(&p, &d, 12));
    if (t > 0x1000 && s < t) {
        return;
    }
    b->m_43E += b->m_frameMs * 3;
    if (b->m_43E > 0x1000) {
        b->m_43E = 0x1000;
    }
    b->m_52B = 1;
}

/* The old chunk_12b: chunk_12's MotoGroundDrag (docs/matching/issue-13-langimg-chunk12.md).
 * It was built with -fno-gcse; it matches with the bike file's flags since two of its
 * reads of the motor are written as the original's (below). */

extern "C" {
void MotoSlipstream(CobjetMotoHumain *b, CobjetMotoHumain *o, int again);
void MotoGroundDrag(CobjetMotoHumain *b);
void func_8002A260(void);
int MotoForwardSpeed_12b(CobjetMotoHumain *b, MotoState *m) asm("MotoForwardSpeed");
int abs(int x);
void MotoTurnMove(CobjetMotoHumain *b, Vector3 *v);
void MotoMove(CobjetMotoHumain *b);
void MotoAirPitch(CobjetMotoHumain *b, int steer, int f);
void MotoSprings(CobjetMotoHumain *b);
void MotoSuspensionTravel(CobjetMotoHumain *b, int front);
extern int gGameMode;
extern int D_800D5F30;
void MotoSteer(CobjetMotoHumain *b);
void MotoResetSuspension(CobjetMotoHumain *b);
void MotoGroundForce(CobjetMotoHumain *b);
void MotoTurn(CobjetMotoHumain *b);
// VecSubTo (a - b) as this file's original saw it: returning nothing.
// The definition (chunk_68) returns d; declared so, MotoMove's last
// copy gets its registers swapped.
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void VecPerpY_12b(Vector3 *out, Vector3 *in) asm(
    "VecPerpY"); // returns out (chunk_08), declared void as this file saw it
void VecScaleToLength(Vector3 *v, int len, int shift);
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF_12b(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyL_12b(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The bike's drag on the ground: the rolling resistance and the slip's
 * (0x308), and the grip's (0x300) by the motor's kind, from the ends at
 * 0x104/0x10C of the motor (the grip ramp at 0x29A for kind 2); a wheelie
 * held too long on kind 1 or 2 makes the owner fall (-4). Built with
 * -fno-gcse: with GCSE the motor's flags are kept in a register across the
 * second test, where the original loads them again. 0x14A read into a
 * variable before the two pointers are set (the original's load order),
 * the pointers declared without initializers and set after it, and a
 * motor pointer of its own in each branch (one shared pointer is one
 * pseudo, in one register everywhere). */
void MotoGroundDrag(CobjetMotoHumain *b) {
    int f;

    if (!b->m_state->m_onGround) {
        return;
    }
    if (b->m_throttleHeld) {
        f = b->m_motor->m_rollingResistance;
    } else {
        f = b->m_motor->m_rollingResistance * 3;
    }
    if (b->m_offRoad & 1) {
        if (abs(MotoForwardSpeed_12b(b, 0)) > 0xF000) {
            f += MULSHIFT(0x36B0, abs(MotoForwardSpeed_12b(b, 0)), 12) / (b->m_topSpeed / 4096);
        }
    } else if (b->m_offRoad & 2) {
        if (b->m_58 == 2) {
            if (abs(MotoForwardSpeed_12b(b, 0)) > 0x7000) {
                f += MULSHIFT(0xFA0, abs(MotoForwardSpeed_12b(b, 0)), 12) / (b->m_topSpeed / 4096);
            }
        } else if (abs(MotoForwardSpeed_12b(b, 0)) > 0xF000) {
            f += MULSHIFT(0x1F40, abs(MotoForwardSpeed_12b(b, 0)), 12) / (b->m_topSpeed / 4096);
        }
    }
    b->m_drag.vz += f;
    if (b->m_58 == 2) {
        int dot = VecDotShift(&b->m_330, &b->m_velocity, 31);

        if (b->m_offRoad & 2 && b->m_speed > 0x3000 && dot < 0x333) {
            b->m_4DC += b->m_frameMs;
            if (b->m_4DC > 150) {
                b->m_54->m_187 = -4;
                b->m_4DC = 0;
            }
        } else {
            b->m_4DC = 0;
        }
    }
    f = 0;
    if (b->m_58 == 1) {
        int a = b->m_braking;
        Vector3 *v;
        Vector3 *h;
        int dot;

        h = &b->m_330;
        v = &b->m_velocity;
        if (a || (b->m_throttleHeld && !b->m_4D9)) {
            int x, k;
            Motor *mo;

            b->m_4DC = 0;
            x = MotoForwardSpeed_12b(b, 0);
            if (x > 0xA000) {
                mo = b->m_motor;
                k = mo->m_10C;
            } else if (x < 0) {
                mo = b->m_motor;
                k = mo->m_104;
            } else {
                mo = b->m_motor;
                k = mo->m_104 - (mo->m_104 - mo->m_10C) * x / 40960;
            }
            f = MULSHIFT(b->m_32C, k, 12) / 4096;
            if (mo->m_108) {
                if (mo->m_108 << 12 < b->m_speed) {
                    f = 0;
                } else {
                    f = f * (0x1000 - (b->m_speed << 12) / (mo->m_108 << 12)) / 4096;
                }
            }
        } else if (b->m_4D9) {
            int c, w;
            Motor *mo = b->m_motor;

            f = MULSHIFT(b->m_32C, mo->m_10C, 12) / 4096;
            c = abs(b->m_slide);
            if (c > 0x1000) {
                c = 0x1000;
            }
            w = 0x1000 - b->m_speed / (b->m_topSpeed / 4096);
            if (w < 0x400) {
                w = 0x400;
            }
            c += w;
            if (c > 0x1000) {
                c = 0x1000;
            }
            f = f * c / 4096;
            if (b->m_speed <= 0x7FFF) {
                int g = MULSHIFT(b->m_32C, mo->m_104, 12) / 4096;

                f = g + MULSHIFT(f - g, b->m_speed, 12) / 8;
            }
        } else {
            f = MULSHIFT(b->m_32C, b->m_motor->m_104, 12) / 4096;
        }
        dot = VecDotShift(h, v, 31);
        if (b->m_speed > 0xA000 && (!b->m_throttleHeld ? dot < 0x199 : dot < -0x199)) {
            b->m_4DC += b->m_frameMs;
            if (b->m_4DC > 300) {
                b->m_54->m_187 = -4;
                b->m_4DC = 0;
            }
        } else {
            b->m_4DC = 0;
        }
    } else {
        Motor *mo = b->m_motor;

        if (mo->m_20 & 1 && b->m_48C) {
            if (b->m_speed <= 0x9FFF) {
                f = MULSHIFT(b->m_32C, mo->m_10C, 12) / 4096;
            }
        } else {
            // The motor read from the bike again: GCSE then shares that load with mo,
            // and its m_20 is loaded again, as the original (mo->m_20 is shared)
            if (!(b->m_motor->m_20 & 1)) {
                if (b->m_offRoad & 2) {
                    b->m_29A += b->m_frameMs;
                } else if (b->m_29A > 0) {
                    b->m_29A -= b->m_frameMs;
                } else {
                    goto still;
                }
                b->m_29A = b->m_29A < 0 ? 0 : b->m_29A > 300 ? 300 : b->m_29A;
                if (b->m_offRoad & 2 || b->m_29A >= 300) {
                    b->m_29A = 300;
                    f = MULSHIFT(b->m_32C, b->m_motor->m_10C, 12) / 4096;
                } else if (b->m_29A <= 0) {
                    b->m_29A = 0;
                    f = MULSHIFT(b->m_32C, b->m_motor->m_104, 12) / 4096;
                } else {
                    Motor *m3 = b->m_motor;

                    f = MULSHIFT(b->m_32C, m3->m_104 - (m3->m_104 - m3->m_10C) * b->m_29A / 300,
                                 12) /
                        4096;
                }
                goto done;
            }
        still:
            // Stored before the motor is read: the store keeps GCSE from sharing the
            // load with mo's, so it's loaded again, as the original
            b->m_29A = 0;
            {
                Motor *m2 = b->m_motor;

                f = MULSHIFT(b->m_32C, m2->m_104, 12) / 4096;
                if (m2->m_108) {
                    if (m2->m_108 << 12 < b->m_speed) {
                        f = 0;
                    } else {
                        f = f * (0x1000 - b->m_speed / m2->m_108) / 4096;
                    }
                }
            }
        }
    }
done:
    b->m_drag.vx += f;
    if (b->m_488 > 0 && b->m_488 != 0x1000) {
        b->m_drag.vx = b->m_drag.vx * b->m_488 / 4096;
    }
}

/* The old chunk_12c (to chunk_17's head) */

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* chunk_12 from func_8002A260 on (docs/matching/issue-13-langimg-chunk12.md). */

extern "C" {
void MotoSlipstream(CobjetMotoHumain *b, CobjetMotoHumain *o, int again);
void MotoGroundDrag(CobjetMotoHumain *b);
void func_8002A260(void);
int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m);
int abs(int x);
void MotoTurnMove(CobjetMotoHumain *b, Vector3 *v);
void MotoMove(CobjetMotoHumain *b);
void MotoAirPitch(CobjetMotoHumain *b, int steer, int f);
void MotoSprings(CobjetMotoHumain *b);
void MotoSuspensionTravel(CobjetMotoHumain *b, int front);
extern int gGameMode;
extern int D_800D5F30;
void MotoPlaceWheels_12c(CobjetMotoHumain *b, MotoState *m) asm("MotoPlaceWheels");
void MotoSteer(CobjetMotoHumain *b);
void MotoResetSuspension(CobjetMotoHumain *b);
void MotoGroundForce(CobjetMotoHumain *b);
void MotoSteerAnalog_own(CobjetMotoHumain *b) asm("MotoSteerAnalog");
void MotoSteerDigital_own(CobjetMotoHumain *b) asm("MotoSteerDigital");
void MotoTurn(CobjetMotoHumain *b);
// VecSubTo (a - b) as this file's original saw it: returning nothing.
// The definition (chunk_68) returns d; declared so, MotoMove's last
// copy gets its registers swapped.
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void VecPerpY_12c(Vector3 *out, Vector3 *in) asm(
    "VecPerpY"); // returns out (chunk_08), declared void as this file saw it
void VecScaleToLength(Vector3 *v, int len, int shift);
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF_12c(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyL_12c(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

void func_8002A260(void) {
}

/* The frame's move v turned by half the frame's turn (m_yawStep) when the
 * bike is on the ground and slow (under 1 m/s; not the second motor kind),
 * its length kept. */
void MotoTurnMove(CobjetMotoHumain *b, Vector3 *v) {
    int ok = b->m_58 != 1;

    if (b->m_speed > 0x1000) {
        ok = 0;
    }
    if (ok && b->m_yawStep) {
        int a = b->m_yawStep / 2;

        a <<= 4;

        if (b->m_state->m_onGround && a) {
            int l = VecLength(v);
            Vector3 t, w;

            VecPerpY_12c(&t, v);
            a = MULSHIFT(a, l, 20);
            w = *v;
            if (a) {
                VecScaleToLength(&t, a, 26);
                VecAdd(&w, &t);
                VecScaleToLength(&w, abs(l), 23);
            }
            VecCopyL_12c(v, &w);
        }
    }
}

// The steering (RaceEntryStep): the stick's or the buttons' by the motor's
// flag 2, then the turn it makes
void MotoSteer(CobjetMotoHumain *b) {
    b->m_yawStep = 0;
    if (b->m_motor->m_20 & 2) {
        MotoSteerAnalog_own(b);
    } else {
        MotoSteerDigital_own(b);
    }
    MotoTurn(b);
}

void MotoMove(CobjetMotoHumain *b) {
    Vector3 v, w, u;

    v = b->m_velocity;
    if (b->m_470 != 0x1000) {
        VecMulFix(&v, b->m_470);
    }
    VecShl(&v, 3);
    v.vx = v.vx / 10 * b->m_frameMs / 100;
    v.vy = v.vy / 10 * b->m_frameMs / 100;
    v.vz = v.vz / 10 * b->m_frameMs / 100;
    if (!b->m_40D) {
        MotoTurnMove(b, &v);
    }
    if (b->m_speed > 0x2000) {
        VecCopyL_12c(&b->m_moveDir, &v);
        VecSetLength64(&b->m_moveDir, 20);
    } else {
        VecCopyL_12c(&b->m_moveDir, &v);
        VecSetLength(&b->m_moveDir, 20);
    }
    VecShl(&b->m_moveDir, 6);
    VecCopyL_12c(&b->m_step, &v);
    VecShr(&v, 3);
    VecAddToV(&w, &b->m_state->m_pos, &v);
    VecCopyL_12c(&b->m_nextState->m_pos, &w);
    VecCopyL_12c(&b->m_3C4, &b->m_3DC);
    VecCopyL_12c(&b->m_3D0, &b->m_3E8);
    if (b->m_58) {
        w = b->m_330;
        VecShr(&w, 9);
        VecMulFix(&w, b->m_motor->m_14E);
        VecAddToV(&u, &b->m_nextState->m_pos, &w);
        VecCopyL_12c(&b->m_frontWheel, &u);
        VecCopyL_12c(&w, &b->m_330);
        VecShr(&w, 9);
        VecMulFix(&w, b->m_motor->m_14C);
        VecSubToV(&u, &b->m_frontWheel, &w);
        VecCopyL_12c(&b->m_rearWheel, &u);
    } else {
        MotoPlaceWheels_12c(b, b->m_nextState);
    }
    VecCopyL_12c(&b->m_3DC, &b->m_frontWheel);
    VecCopyL_12c(&b->m_3E8, &b->m_rearWheel);
}

// The pitch in the air, from the stick's y (steer; analog when f) or the
// buttons 0x100/0x200 into m_pitchRate (in the race's state 6, the stick
// sets the pitch itself); left alone (m_43D), the pitch follows the flight
// (the heading's slope against the move's), and it's kept within the
// motor's m_15C. In state 6 the scaled difference and its share of the
// input are in one variable (g), added to m_pitch as it is stored.
void MotoAirPitch(CobjetMotoHumain *b, int steer, int f) {
    MotoState *m = b->m_state;
    int i;

    if (m->m_onGround) {
        if (m->m_00 & 0x200) {
            b->m_411 = 0;
        } else {
            b->m_411 = 1;
        }
        m = b->m_state;
        if (m->m_onGround) {
            return;
        }
    }
    if (!(m->m_00 & 0x200)) {
        b->m_411 = 1;
    }
    if (b->m_lastState->m_onGround) {
        b->m_3A4 = 0;
        b->m_pitchRate = 0;
        b->m_43D = 0;
        if (!D_800D5F30) {
            b->m_43D = 1;
        } else if (gRace->m_race->m_10->m_state == 6) {
            b->m_43D = 1;
        }
    } else {
        if (b->m_411) {
            if (f) {
                if (gRace->m_race->m_10->m_state == 6) {
                    int a = abs(steer);
                    int g, c;

                    if (a < 15) {
                        b->m_43D = 1;
                        goto tail;
                    }
                    b->m_pitchRate = 0;
                    g = 0;
                    if (steer > 0) {
                        g = -0x1000;
                    } else if (steer < 0) {
                        g = 0x1000;
                    }
                    c = b->m_pitch;
                    g = (g - c) / 32;
                    g = g * a / 127;
                    b->m_43D = 0;
                    b->m_pitch = c + g;
                } else if (abs(steer) < 15) {
                    b->m_43D = 1;
                } else {
                    b->m_43D = 0;
                    b->m_pitchRate = (b->m_pitchRate + -(steer * 3 << 11) / 127) / 2;
                }
                goto tail;
            }
            if (b->m_state->m_00 & 0x200) {
                b->m_43D = 0;
                b->m_pitchRate = (b->m_pitchRate - 0x1000) / 2;
                goto tail;
            }
        }
        if (b->m_state->m_00 & 0x100) {
            b->m_43D = 0;
            b->m_pitchRate = (b->m_pitchRate + 0x1000) / 2;
            goto tail;
        }
        if (b->m_braking) {
            if (!b->m_43D) {
                b->m_43D = 1;
                goto tail;
            }
        } else if (!b->m_43D) {
            b->m_pitchRate -= b->m_pitchRate / 8;
        }
        if (gRace->m_race->m_10->m_state == 6 && !b->m_43D) {
            b->m_43D = 1;
        }
    }
tail:
    if (b->m_braking) {
        b->m_3A4 = 1;
    }
    if (b->m_43D) {
        int d, e;

        b->m_pitchRate = 0;
        d = (b->m_330.vy >> 14) - (b->m_moveDir.vy >> 14);
        b->m_pitchTorque.vx = 0;
        if (d >= -0x666) {
            if (d < 0x667) {
                e = d;
            } else {
                e = 0x666;
            }
        } else {
            e = -0x666;
        }
        d = e;
        b->m_pitch += d * 368 / 4096;
    }
    i = 0;
    while (b->m_motor->m_15C < b->m_pitch && i < 100) {
        b->m_pitch -= b->m_motor->m_15C;
        i++;
    }
    while (b->m_pitch < -b->m_motor->m_15C && i < 200) {
        i++;
        b->m_pitch += b->m_motor->m_15C;
    }
    if (i >= 100) {
        b->m_pitch = 0;
    }
}

// r clamped to 0..1 (4.12): the inner test on a copy, so that all three
// arms go into one temporary (chunk_10's MotoEngineTorque has the same clamp)
static inline int Clamp1(int r) {
    int s = r;

    return r < 0 ? 0 : s <= 0x1000 ? r : 0x1000;
}

/* on set in each arm (the copies' tails then cross-jump into the last's),
 * the slope shifted in place and negated in the product, the speed's
 * factor in a local of its own (docs/matching/issue-13-langimg-chunk12.md) */
/* The slope's pull along the ground's normal (front, back or both
 * wheels'), times a grip k that depends on the speed, the motor's kind and
 * flags; on the ground in race state 6, or in a mode, the slope is first
 * pushed towards level. */
void MotoGroundForce(CobjetMotoHumain *b) {
    Vector3 n, t;
    int on = 0;
    int k, s, f, flat;

    b->m_32C = 0;
    if (*(int *)b->m_52C) {
        if (b->m_state->m_frontDown || b->m_state->m_backDown) {
            on = 1;
            VecAddToV(&t, &b->m_frontNormal, &b->m_rearNormal);
            VecCopyL_12c(&n, &t);
            n.vy = 0;
            VecSetLength(&n, 12);
        }
    } else {
        MotoState *m = b->m_state;

        if (m->m_frontDown) {
            if (m->m_backDown) {
                on = 1;
                VecCopyF_12c(&n, &b->m_FC);
            } else {
                on = 1;
                VecCopyF_12c(&n, &b->m_frontNormal);
            }
        } else if (m->m_backDown) {
            on = 1;
            VecCopyF_12c(&n, &b->m_rearNormal);
        }
    }
    if (!on) {
        return;
    }
    k = 0x62;
    if (b->m_40F && !b->m_554) {
        int g;

        if (b->m_speed > 0x5000) {
            g = 0x400;
        } else {
            g = 0x1000 - (b->m_speed / 5 * 3) / 4;
        }
        k = g * k / 4096;
    }
    if (b->m_58 && b->m_boost) {
        k = 0x93;
    }
    if (b->m_58 == 3) {
        if (b->m_554 > 0) {
            k = 0x93;
        }
        if (b->m_boost) {
            k = 0xC4;
        }
    }
    flat = 0;
    s = -n.vy;
    if (gRace->m_race->m_10->m_state == 6 && b->m_throttleHeld) {
        s += 0x1000;
        s <<= 2;
        s = Clamp1(s) - 0x1000;
        flat = 1;
    }
    if (b->m_415) {
        s += 0x1000;
        s <<= 2;
        s = Clamp1(s) - 0x1000;
        flat = 1;
    }
    b->m_32C = -s * k * b->m_motor->m_mass / 10;
    f = k * (b->m_motor->m_mass << 12) / 10;
    if (flat) {
        f = b->m_32C;
    }
    t = n;
    VecMulShift(&t, f, 24);
    VecAdd(&b->m_force, &t);
}

void MotoResetSuspension(CobjetMotoHumain *b) {
    b->m_lastState->m_frontTravel = b->m_motor->m_A4;
    b->m_state->m_frontTravel = b->m_motor->m_A4;
    b->m_lastState->m_backTravel = b->m_motor->m_A8;
    b->m_state->m_backTravel = b->m_motor->m_A8;
}

/* The springs: each wheel's (front with the motion's 0x14 and 0x1C, rear with
 * 0x18 and 0x20) stiffness and damping, raised by the motor's tuning entry,
 * two thirds of it for a slow bike whose owner's value at 0x4FA is under
 * 0x1000, into the force's y at 0x2F8; then the value at 0x554's change
 * against 0x55C pushes it too, and kind 3 bikes in the air get a push along
 * their heading. */
void MotoSprings(CobjetMotoHumain *b) {
    int half = 0;
    int kind;
    MotoState *m;
    int s;

    if ((u8)(b->m_58 - 1) < 2 && b->m_speed <= 0x1000) {
        half = b->m_54->m_4FA < 0x1000;
    }
    m = b->m_state;
    if (m->m_frontDown) {
        Motor *mo = b->m_motor;
        int k = mo->m_E0;
        int d = mo->m_E8;

        if (mo->m_16C && !b->m_58) {
            if (mo->m_config.m_setups[mo->m_setup].m_suspension == 1) {
                k += 1000;
                d += 100;
            } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
                k += 2000;
                d += 200;
            }
        }
        if (half) {
            k = k * 2 / 3;
        }
        b->m_force.vy += k * (mo->m_A4 - m->m_frontTravel) / 0x20000 +
                         (-d * (m->m_frontTravel - b->m_lastState->m_frontTravel) / b->m_dt >> 5);
    }
    kind = b->m_58;
    m = b->m_state;
    if ((s8)kind) {
        s = b->m_554 - b->m_55C;
        if (s) {
            Motor *mo = b->m_motor;

            s = s * mo->m_mass / b->m_dt;
            if (m->m_onGround) {
                int r;

                if (s < 0) {
                    r = s * 3686;
                } else {
                    int c = 0x1000;

                    if (mo->m_16C) {
                        if ((s8)kind == 2 && gGameMode == 4) {
                            c = 0xCCC;
                        } else if (!mo->m_config.m_setups[mo->m_setup].m_suspension) {
                            c = 0x1333;
                        } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
                            c = 0xCCC;
                        }
                    }
                    if ((s8)b->m_58 == 3) {
                        c = 0x1000;
                    }
                    do {
                        r = s * c;
                    } while (0);
                }
                b->m_force.vy += r / 4096;
            }
        }
        kind = b->m_58;
        m = b->m_state;
        if ((s8)kind == 3 && !m->m_onGround && b->m_braking && s > 0) {
            Vector3 h, w;

            h = b->m_330;
            VecShr(&h, 14);
            VecNegTo(&w, &h);
            VecCopyL_12c(&h, &w);
            VecMulFix(&h, s << 1);
            VecAdd(&b->m_force, &h);
        }
    }
    m = b->m_state;
    if (m->m_backDown) {
        Motor *mo = b->m_motor;
        int k = mo->m_E4;
        int d = mo->m_EC;

        if (mo->m_16C && !b->m_58) {
            if (mo->m_config.m_setups[mo->m_setup].m_suspension == 1) {
                k += 1000;
                d += 100;
            } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
                k += 2000;
                d += 200;
            }
        }
        if (half) {
            k = k * 2 / 3;
        }
        b->m_force.vy += k * (mo->m_A8 - m->m_backTravel) / 0x20000 +
                         (-d * (m->m_backTravel - b->m_lastState->m_backTravel) / b->m_dt >> 5);
    }
}

/* A wheel's suspension travel (the front's with front set, else the
 * rear's) from the wheel's height: its speed limited both ways (for some
 * motors), then kept within the motor's range, the wheel moved with it. */
void MotoSuspensionTravel(CobjetMotoHumain *b, int front) {
    if (front) {
        b->m_nextState->m_frontTravel = b->m_frontWheel.vy - b->m_frontGroundY + b->m_motor->m_B4;
        if (b->m_58 && b->m_nextState->m_frontDown) {
            MotoState *s = b->m_nextState;
            int t = b->m_dt2;
            int base = b->m_state->m_frontTravel;
            int d = s->m_frontTravel - base;
            int q = 0x4000000 / t;
            int v = MULSHIFT(d, MULSHIFT(q, q, 13), 13);
            Motor *m = b->m_motor;

            if (m->m_D0 < v) {
                s->m_frontTravel = base + MULSHIFT(m->m_D0, t * t, 26);
            } else if (v < -m->m_CC) {
                s->m_frontTravel = base + MULSHIFT(-m->m_CC, t * t, 26);
                b->m_frontWheel.vy =
                    b->m_nextState->m_frontTravel + b->m_frontGroundY - b->m_motor->m_B4;
            }
        }
        if (b->m_nextState->m_frontTravel < b->m_motor->m_BC) {
            b->m_nextState->m_frontTravel = b->m_motor->m_BC;
            b->m_frontWheel.vy =
                b->m_nextState->m_frontTravel + b->m_frontGroundY - b->m_motor->m_B4;
        } else {
            MotoState *s = b->m_nextState;
            int top = b->m_motor->m_AC - b->m_motor->m_C0;

            if (top < s->m_frontTravel) {
                s->m_frontTravel = top;
            }
        }
    } else {
        b->m_nextState->m_backTravel = b->m_rearWheel.vy - b->m_rearGroundY + b->m_motor->m_B8;
        if (b->m_58 && b->m_nextState->m_backDown) {
            MotoState *s = b->m_nextState;
            int t = b->m_dt2;
            int base = b->m_state->m_backTravel;
            int d = s->m_backTravel - base;
            int q = 0x4000000 / t;
            int v = MULSHIFT(d, MULSHIFT(q, q, 13), 13);
            Motor *m = b->m_motor;

            if (m->m_D0 < v) {
                s->m_backTravel = base + MULSHIFT(m->m_D0, t * t, 26);
            } else if (v < -m->m_CC) {
                s->m_backTravel = base + MULSHIFT(-m->m_CC, t * t, 26);
                b->m_rearWheel.vy =
                    b->m_nextState->m_backTravel + b->m_rearGroundY - b->m_motor->m_B8;
            }
        }
        if (b->m_nextState->m_backTravel < b->m_motor->m_C4) {
            b->m_nextState->m_backTravel = b->m_motor->m_C4;
            b->m_rearWheel.vy = b->m_nextState->m_backTravel + b->m_rearGroundY - b->m_motor->m_B8;
        } else {
            MotoState *s = b->m_nextState;
            int top = b->m_motor->m_B0 - b->m_motor->m_C8;

            if (top < s->m_backTravel) {
                s->m_backTravel = top;
            }
        }
    }
}

/* The old chunk_13 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-14-langimg-chunk13.md). */

extern "C" {
void VecScaleToLength(Vector3 *v, int len, int shift);
int func_8006BBC4(AnimChan *c, int dt);

int MotoFollowGround(CobjetMotoHumain *b, Vector3 *v, Vector3 n, int k, int f);
int MotoGroundAt(CobjetMotoHumain *b, CollPos *g, Vector3 *p, Vector3 *n, int y, int f);
int MotoFollowGround1(CobjetMotoHumain *b, Vector3 *v, Vector3 n);
void func_8002D3C0(CobjetMotoHumain *b, int a, int c);
void MotoGroundContacts(CobjetMotoHumain *b, Vector3 *p0, Vector3 *n0, Vector3 *p1, Vector3 *n1);
int func_80063A04(CobjetMotoHumain *b);
int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m);
void MotoUpdateSpeed(CobjetMotoHumain *b);
void MotoSuspensionTravel(CobjetMotoHumain *b, int front);
}

static inline void VecCopyL_13(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetVec13(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* A wheel's ground: its place g moved to p; off the surface, p at the
 * wheel's ground height y (not under 0), the normal straight up, and 0;
 * on it, p on the face (its height if f, else pushed out of it), its
 * normal, and 1. RaceEntryStep does the same inline. */
int MotoGroundAt(CobjetMotoHumain *b, CollPos *g, Vector3 *p, Vector3 *n, int y, int f) {
    Vector3 m, t;
    int r = 1;

    t = *p;
    if (CollPosMove(g, p) != -1) {
        VecCopyL_13(p, &t);
        p->vy = y;
        if (y < 0) {
            p->vy = 0;
        }
        SetVec13(&m, 0, 0x4000000, 0);
        r = 0;
    } else if (f) {
        p->vy = CollFaceHeight(g->m_face, p, &m);
    } else {
        CollFacePushOut(g->m_face, p, p, &m);
    }
    VecCopyL_13(n, &m);
    return r;
}

// Called for their side effect; declared void so $v0 is free around them
void VecNegToV(Vector3 *d, Vector3 *s) __asm__("VecNegTo");
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");
/* The bike's wheels on the ground (from chunk_38): the front and back
 * contacts' points (pf, pb) and normals (nf, nb), each taken when its
 * normal points up. On a bike (not kind 3) moving or on the ground with
 * the front down, a wheelie or stoppie by the slope across the bike (0x424)
 * tilts the front point, which is then put back on the ground. On kind 3,
 * a step too high for a wheel (0x114 front, 0x118 back) bounces the
 * velocity off it, and 0x52E/0x52F hold the wheels back at a wall. Then the
 * wheels are kept within the suspension's travel (the other wheel moved
 * when one is pushed up), the middle set between them, a fall flagged
 * (0x52C/0x52D) when a wheel lands, the pitch (0x154), the ground's normal
 * under the higher wheel (0x3B8) and the lean's limit (0x3B0). */
void MotoGroundContacts(CobjetMotoHumain *b, Vector3 *p0, Vector3 *n0, Vector3 *p1, Vector3 *n1) {
    Vector3 nf;
    Vector3 nb;
    Vector3 pf;
    Vector3 pb;
    Vector3 o254;
    Vector3 o260;
    Vector3 d;
    Vector3 e;
    Vector3 h;
    Vector3 t;
    Vector3 i;
    Vector3 j;
    Vector3 k;
    Vector3 m;
    Vector3 l;
    int old24C;
    int old250;
    int fast;
    int gap;
    int st;
    int moved;

    nf = *n0;
    VecShr(&nf, 14);
    nb = *n1;
    VecShr(&nb, 14);
    pf = *p0;
    VecShl(&pf, 5);
    pb = *p1;
    VecShl(&pb, 5);
    o254 = b->m_frontNormal;
    o260 = b->m_rearNormal;
    old24C = b->m_frontGroundY;
    old250 = b->m_rearGroundY;
    if (nf.vy > 0) {
        VecCopyL_13(&b->m_frontNormal, &nf);
        b->m_frontGroundY = pf.vy;
    }
    if (nb.vy > 0) {
        VecCopyL_13(&b->m_rearNormal, &nb);
        b->m_rearGroundY = pb.vy;
    }
    b->m_416 = 0;
    b->m_424 = 0;
    if (b->m_frontGroundY + b->m_motor->m_B4 >= b->m_frontWheel.vy) {
        b->m_nextState->m_frontDown = 1;
    } else {
        b->m_nextState->m_frontDown = 0;
    }
    if (b->m_58 && b->m_58 != 3 && (b->m_throttleHeld || b->m_speed > 0x6000) &&
        b->m_nextState->m_frontDown) {
        int s, lim, a, sign, dt, y;
        Vector3 *pt;
        Vector3 *pi;
        Vector3 *pm;

        VecSubToV(&d, &b->m_frontWheel, &b->m_3C4);
        VecShr(&d, 5);
        e.vx = d.vz;
        e.vy = 0;
        e.vz = -d.vx;
        VecSetLength(&e, 12);
        s = VecDotShift(&e, &b->m_frontNormal, 12);
        lim = 0x555;
        if (b->m_58 == 1) {
            lim = 0x666;
        }
        a = s >= 0 ? s : -s;
        if (a > lim) {
            // A copy of a for the limit's test and the other arm's difference, in $a3 as the
            // original's (kept by OPAQUE, a workaround: CSE merges it with a), made before the sign
            // (its do { } while (0) keeps sched1 from moving it above the copy)
            int aa = a;

            OPAQUE(aa);
            do {
                sign = 0;
            } while (0);
            if (s < 0) {
                sign = -1;
            } else if (s > 0) {
                sign = 1;
            }
            if (b->m_58 == 1) {
                if (aa < lim + 0x4CC) {
                    s = (a - lim) * (lim + 0x4CC) / 1228;
                    goto neg;
                }
            } else {
                s = ((aa - lim) << 12) / (0x1000 - lim);
            neg:
                if (sign < 0) {
                    s = -(s >= 0 ? s : -s);
                }
            }
            VecCopyL_13(&h, &b->m_frontNormal);
            h.vy = 0;
            VecSetLength(&h, 12);
            VecSubToV(&t, &b->m_frontWheel, &b->m_3C4);
            VecCopyL_13(&d, &t);
            dt = VecDotShift(&d, &h, 12);
            if (dt > 0) {
                if (b->m_58 == 1) {
                    s = s * 2 / 3;
                } else {
                    s = s / 2;
                }
            }
            b->m_40E = b->m_40D;
            {
                int r = func_80063A04(b);

                a = s >= 0 ? s : -s;
                if (r == 1) {
                    b->m_40D = r;
                } else {
                    b->m_40D = 0;
                }
            }
            if (b->m_40D) {
                s = a * 3 / 2;
            } else if (b->m_58 == 1) {
                if (a > 0x666) {
                    s = (a - 0x666) * 3 + 0x666;
                }
            } else if (a > 0x800) {
                s = a * 4 - 0x1800;
            }
            if (s > 0x1000) {
                s = 0x1000;
            }
            if (sign < 0 && s > 0) {
                s = -s;
            }
            b->m_424 = s;
            {
                // The product in a local after the store, so the store is scheduled after the
                // mflo (in the quotient's bgez's delay slot) and &i after the division
                int q = (dt >= 0 ? dt : -dt) * (s >= 0 ? s : -s) / 4096;

                pi = &i;
                pt = &t;
                VecMulToK(pi, q, &h);
            }
            VecDivToV(pt, pi, 0x1000);
            VecAddToV(pi, &b->m_frontWheel, pt);
            VecCopyL_13(&b->m_frontWheel, &i);
            j = b->m_frontWheel;
            VecShr(&j, 5);
            if (MotoGroundAt(b, (CollPos *)b->m_frontColl, &j, &k, b->m_frontGroundY, 1)) {
                VecCopyL_13(&nf, &k);
                VecShr(&nf, 14);
                VecCopyL_13(&b->m_frontNormal, &nf);
                VecCopyL_13(&pf, &j);
                VecShl(&pf, 5);
                b->m_frontGroundY = pf.vy;
                if (b->m_58 != 1) {
                    b->m_frontWheel.vy = pf.vy;
                }
            }
            y = b->m_nextState->m_pos.vy;
            pm = &m;
            VecAddToV(&l, &b->m_rearWheel, &b->m_frontWheel);
            VecDivToV(pm, &l, 2);
            VecCopyL_13(&b->m_nextState->m_pos, &m);
            if (b->m_58 == 1) {
                b->m_nextState->m_pos.vy = y;
            }
            b->m_416 = 1;
        }
    }
    {
        int f114;
        int f118;

        f114 = 0;
        f118 = 0;
        d = b->m_frontWheel;
        e = b->m_rearWheel;
        if (b->m_frontGroundY + b->m_motor->m_B4 >= b->m_frontWheel.vy) {
            b->m_nextState->m_frontDown = 1;
        } else {
            b->m_nextState->m_frontDown = 0;
        }
        if (b->m_rearGroundY + b->m_motor->m_B8 >= b->m_rearWheel.vy) {
            b->m_nextState->m_backDown = 1;
        } else {
            b->m_nextState->m_backDown = 0;
        }
        if (b->m_58 == 3) {
            fast = 0;
            gap = 0;
            st = b->m_speed * b->m_dt / 4096;
            st <<= 5;
            if (b->m_frontNormal.vy < 0xAAA) {
                int sp = MotoForwardSpeed(b, 0);

                if (sp > 0) {
                    int lo = b->m_frontWheel.vy;
                    int top = st * 4;

                    if (lo < old24C) {
                        lo = old24C;
                    }
                    gap = b->m_frontGroundY - lo;
                    if (b->m_2DE) {
                        top = st << 6;
                    }
                    if (b->m_frontNormal.vy < 0x555 && gap > 0x4000) {
                        f114 = 1;
                    } else if ((sp > 0x7FFF || !b->m_nextState->m_backDown) &&
                               (gap > 0x10000 || gap > top)) {
                        f114 = 1;
                    }
                }
            } else {
                int g = b->m_frontGroundY - b->m_frontWheel.vy;

                if (MotoForwardSpeed(b, 0) > 0x1000 && g > 0x10000 && st * 2 < g && !b->m_52C[3]) {
                    f114 = 1;
                    fast = 1;
                }
            }
            if (!f114) {
                if (gap > 0x10000) {
                    int lo = b->m_frontWheel.vy;

                    if (lo < old24C) {
                        lo = old24C;
                    }
                    b->m_frontGroundY = lo + 0x10000;
                }
            }
            if (f114) {
                if (b->m_nextState->m_backDown) {
                    Vector3 *pt = &t;
                    Vector3 *ph = &h;

                    b->m_frontGroundY = old24C;
                    VecCopyL_13(&b->m_frontWheel, &b->m_3C4);
                    VecCopyL_13(&b->m_3DC, &b->m_frontWheel);
                    b->m_nextState->m_pos.vy += st;
                    VecSubToV(pt, &b->m_frontWheel, &b->m_nextState->m_pos);
                    VecSubToV(ph, &b->m_nextState->m_pos, pt);
                    VecCopyL_13(&b->m_rearWheel, &h);
                    b->m_pitchTorque.vx += st / 3;
                    VecNegToV(&t, &b->m_velocity);
                    VecDivToV(&h, &t, 2);
                    VecCopyL_13(&b->m_velocity, &h);
                    if (MotoForwardSpeed(b, 0) < 0x4000) {
                        VecMulToK(&h, -4, &b->m_330);
                        VecCopyL_13(&b->m_velocity, &h);
                        VecShr(&b->m_velocity, 9);
                    }
                } else {
                    int dd;

                    if (old24C < b->m_frontGroundY) {
                        b->m_frontGroundY = old24C;
                    }
                    if (fast || (dd = VecDotShift(&b->m_frontNormal, &b->m_velocity, 12)) > 0) {
                        b->m_velocity.vx = -b->m_velocity.vx / 2;
                        b->m_velocity.vz = -b->m_velocity.vz / 2;
                    } else {
                        /* &t and &i in registers of their own before the
                     * second call, &t in $s3: the bike's pointer then
                     * skips it */
                        Vector3 *pt;
                        Vector3 *pi;

                        h = b->m_frontNormal;
                        VecMulFix(&h, dd);
                        pt = &t;
                        pi = &i;
                        VecMulToK(&j, 3, &h);
                        VecDivToV(pi, &j, 2);
                        VecSubToV(pt, &b->m_velocity, pi);
                        VecCopyL_13(&b->m_velocity, &t);
                    }
                }
                MotoUpdateSpeed(b);
                b->m_52C[2] = 0;
            }
            fast = 0;
            if (b->m_rearNormal.vy < 0x555) {
                int s0;

                h = b->m_330;
                h.vy = 0;
                t = b->m_velocity;
                t.vy = 0;
                s0 = VecDotShift(&b->m_rearNormal, &b->m_330, 26);
                if (VecDotShift(&h, &t, 26) < 0 && s0 > 0) {
                    f118 = 0;
                    if (b->m_rearGroundY - b->m_rearWheel.vy > 0x1000) {
                        f118 = 1;
                    }
                }
            } else {
                int g = b->m_rearGroundY - b->m_rearWheel.vy;

                if (MotoForwardSpeed(b, 0) < -0x1000 && g > 0x10000 && st * 2 < g && !b->m_52C[2]) {
                    f118 = 1;
                    fast = 1;
                }
            }
            if (f118 && !f114) {
                int dd;

                if (fast || (dd = VecDotShift(&b->m_rearNormal, &b->m_velocity, 12)) > 0) {
                    h.vx = -b->m_velocity.vx / 2;
                    h.vy = b->m_velocity.vy;
                    h.vz = -b->m_velocity.vz / 2;
                } else {
                    Vector3 *pi;
                    Vector3 *pj;

                    t = b->m_rearNormal;
                    VecMulFix(&t, dd);
                    pi = &i;
                    pj = &j;
                    VecMulToK(&k, 3, &t);
                    VecDivToV(pj, &k, 2);
                    VecSubToV(pi, &b->m_velocity, pj);
                    VecCopyL_13(&h, &i);
                }
                if (b->m_nextState->m_frontDown) {
                    VecCopyL_13(&b->m_velocity, &h);
                    VecScaleToLength(&b->m_velocity, 0x10000, 24);
                } else {
                    VecCopyL_13(&b->m_velocity, &h);
                }
                MotoUpdateSpeed(b);
                if (b->m_speed < 0x800) {
                    VecScaleToLength(&b->m_velocity, 0x10000, 24);
                    MotoUpdateSpeed(b);
                }
            }
            if (b->m_frontNormal.vy < 0x400) {
                int s0 = VecDotShift(&b->m_frontNormal, &b->m_330, 26);
                int sp = MotoForwardSpeed(b, 0);

                if (s0 > 0 && (sp > 0 || b->m_52C[2])) {
                    if (b->m_state->m_onGround) {
                        b->m_52C[2] = 1;
                    }
                } else {
                    b->m_52C[2] = 0;
                }
            } else if (b->m_52C[2] && b->m_frontWheel.vy <= b->m_frontGroundY &&
                       b->m_frontGroundY - 0xAAAA < b->m_frontWheel.vy) {
                b->m_52C[2] = 0;
            }
            if (b->m_rearNormal.vy < 0x400) {
                if (VecDotShift(&b->m_rearNormal, &b->m_330, 26) < 0) {
                    int sp = MotoForwardSpeed(b, 0);

                    if (b->m_state->m_onGround && sp < 0x1000 && sp >= -0x1FFF) {
                        b->m_52C[3] = 1;
                    }
                } else {
                    b->m_52C[3] = 0;
                }
            } else if (b->m_52C[3] && b->m_rearWheel.vy <= b->m_rearGroundY &&
                       b->m_rearGroundY - 0xAAAA < b->m_rearWheel.vy) {
                b->m_52C[3] = 0;
            }
            if (b->m_52C[2] && old24C < b->m_frontGroundY) {
                b->m_frontGroundY = old24C;
                VecCopyL_13(&b->m_frontNormal, &o254);
                if (MotoForwardSpeed(b, 0) > 0 && b->m_frontWheel.vy < b->m_rearWheel.vy) {
                    VecSubToV(&h, &b->m_3C4, &b->m_frontWheel);
                    h.vy = 0;
                    if (VecDotShift(&b->m_frontNormal, &h, 17) > 0) {
                        VecAdd(&b->m_frontWheel, &h);
                        VecAdd(&b->m_state->m_pos, &h);
                        VecAdd(&b->m_rearWheel, &h);
                    }
                }
            }
            if (b->m_52C[3] && old250 < b->m_rearGroundY) {
                b->m_rearGroundY = old250;
                VecCopyL_13(&b->m_rearNormal, &o260);
                if (b->m_frontWheel.vy > b->m_rearWheel.vy) {
                    VecSubToV(&h, &b->m_3D0, &b->m_rearWheel);
                    h.vy = 0;
                    if (VecDotShift(&b->m_rearNormal, &h, 17) > 0) {
                        VecAdd(&b->m_frontWheel, &h);
                        VecAdd(&b->m_state->m_pos, &h);
                        VecAdd(&b->m_rearWheel, &h);
                    }
                }
            }
        }
        MotoSuspensionTravel(b, 1);
        moved = 0;
        {
            Motor *mo = b->m_motor;
            int y = b->m_frontGroundY;
            int g = b->m_frontWheel.vy;
            int top = mo->m_BC + y - mo->m_B4;

            if (top >= g) {
                b->m_frontWheel.vy = top;
                b->m_nextState->m_frontDown = 1;
                if (b->m_58) {
                    // the front wheel read first, as the original loads it
                    int fy = b->m_frontWheel.vy;
                    int mid = b->m_nextState->m_pos.vy;
                    int o = b->m_rearWheel.vy;

                    b->m_rearWheel.vy = mid - (fy - mid);
                    if (o < b->m_rearWheel.vy) {
                        b->m_rearWheel.vy = o;
                    } else {
                        moved = 1;
                    }
                }
            } else if (y + mo->m_B4 - mo->m_C0 >= g) {
                b->m_nextState->m_frontDown = 1;
            } else {
                b->m_nextState->m_frontDown = 0;
            }
        }
        if (b->m_rearGroundY + b->m_motor->m_B8 >= b->m_rearWheel.vy) {
            b->m_nextState->m_backDown = 1;
        } else {
            b->m_nextState->m_backDown = 0;
        }
        MotoSuspensionTravel(b, 0);
        {
            Motor *mo = b->m_motor;
            int y = b->m_rearGroundY;
            int g = b->m_rearWheel.vy;
            int top = mo->m_C4;
            top += y;
            top -= mo->m_B8;

            if (top >= g) {
                b->m_rearWheel.vy = top;
                b->m_nextState->m_backDown = 1;
                if (b->m_58) {

                    if (!b->m_nextState->m_frontDown) {
                        int up = b->m_velocity.vy > -0x20000;

                        if (!b->m_lastState->m_onGround && b->m_airTime > 200) {
                            up = 0;
                        }
                        if (b->m_braking) {
                            up = 0;
                        }
                        if (up) {
                            int dy = b->m_rearWheel.vy - e.vy;

                            if (dy > 0) {
                                b->m_nextState->m_pos.vy += dy;
                                b->m_frontWheel.vy += dy;
                            }
                        } else {
                            int o = b->m_frontWheel.vy;
                            int n = b->m_nextState->m_pos.vy +
                                    (b->m_nextState->m_pos.vy - b->m_rearWheel.vy);

                            b->m_frontWheel.vy = n;
                            if (o < n) {
                                b->m_frontWheel.vy = o;
                            } else {
                                Motor *m2 = b->m_motor;
                                int y2 = b->m_frontGroundY;
                                int t2 = m2->m_BC + y2 - m2->m_B4;

                                moved = 1;
                                if (t2 >= n) {
                                    b->m_frontWheel.vy = t2;
                                    b->m_nextState->m_frontDown = 1;
                                } else if (y2 + m2->m_B4 - m2->m_C0 >= n) {
                                    b->m_nextState->m_frontDown = 1;
                                } else {
                                    b->m_nextState->m_frontDown = 0;
                                }
                            }
                        }
                    }
                }
            } else if (y + mo->m_B8 - mo->m_C8 >= g) {
                b->m_nextState->m_backDown = 1;
            } else {
                b->m_nextState->m_backDown = 0;
            }
        }
        if (!*(u16 *)b->m_52C) {
            if (b->m_58 == 3) {
                if (!f114) {
                    int dy =
                        (b->m_rearWheel.vy + b->m_frontWheel.vy) / 2 - b->m_nextState->m_pos.vy;

                    if (dy >= 0) {
                        b->m_nextState->m_pos.vy += dy;
                    }
                }
            } else if (b->m_nextState->m_backDown || b->m_nextState->m_frontDown) {
                b->m_nextState->m_pos.vy = (b->m_rearWheel.vy + b->m_frontWheel.vy) / 2;
            }
        } else if (b->m_52C[0] && b->m_nextState->m_frontDown) {
            b->m_54->m_187 = -1;
            b->m_52C[0] = 0;
            b->m_52C[2] = 0;
            b->m_52C[3] = 0;
        } else if (b->m_52C[1] && b->m_nextState->m_backDown) {
            b->m_54->m_187 = -2;
            b->m_52C[1] = 0;
            b->m_52C[2] = 0;
            b->m_52C[3] = 0;
        }
        {
            int len;

            VecSubToV(&h, &b->m_frontWheel, &b->m_rearWheel);
            h.vy = b->m_frontGroundY - b->m_rearGroundY;
            VecShr(&h, 5);
            len = VecLength(&h);
            if (len > 0 && (b->m_nextState->m_backDown || b->m_nextState->m_frontDown)) {
                b->m_154 = -(((b->m_frontGroundY - b->m_rearGroundY) >> 5 << 12) / len);
            } else {
                b->m_154 = 0;
            }
        }
        if (b->m_frontNormal.vy < b->m_rearNormal.vy) {
            VecCopyL_13(&b->m_3B8, &b->m_frontNormal);
        } else {
            VecCopyL_13(&b->m_3B8, &b->m_rearNormal);
        }
        if (b->m_58 && moved) {
            int a;

            VecSubToV(&i, &b->m_frontWheel, &b->m_rearWheel);
            VecCopyL_13(&t, &i);
            VecSetLength(&t, 17);
            t.vy >>= 5;
            a = -t.vy;
            {
                int v = a < -0xE66 ? -0xE66 : a > 0xE66 ? 0xE66 : a;

                b->m_pitch = v;
            }
        }
    }
}

/* On both wheels (MotoLanding): a velocity v going into the ground (of
 * normal n) turned along it, by k of the difference (the suspension's
 * share, all of it in some cases), less a margin by the motor's kind
 * and setup; its length kept if it grew (or if f), and cut at speed by
 * the motor's m_168. 1 when it changed. */
int MotoFollowGround(CobjetMotoHumain *b, Vector3 *v, Vector3 n, int k, int f) {
    int r;
    int dot = VecDotShift(v, &n, 12);

    r = 0;
    if (dot < 0) {
        int len = VecLength64(v);
        int h = 0;
        int y, d;
        int lim, kind, div;

        if (n.vy) {
            h = -MathShlDiv(MULSHIFT(v->vx, n.vx, 12) + MULSHIFT(v->vz, n.vz, 12), 12, n.vy);
        }
        y = v->vy;
        d = h - y;
        if (gRace->m_race->m_10->m_state == 6) {
            if (d > 0x10000) {
                d -= 0x10000;
            } else {
                d = 0;
            }
            if (b->m_groundTime >= 200) {
                if (n.vy >= 0xFC1) {
                    k = 0x200;
                } else {
                    k = 0x1000;
                }
            } else {
                k = 0x200;
            }
        }
        kind = b->m_58;
        if (kind == 1) {
            k = 0x1000;
            lim = 8;
            div = 8;
            if (b->m_motor->m_16C) {
                int g = b->m_motor->m_config.m_setups[b->m_motor->m_setup].m_suspension;

                if (g == 0) {
                    lim = 6;
                } else if (g == 1) {
                    lim = 8;
                    div = 7;
                } else if (g == 2) {
                    lim = 10;
                    div = 6;
                }
            }
            if (d > lim << 17) {
                d -= lim << 17;
            } else {
                d /= div;
            }
        } else if (kind == 3) {
            k = 0x1000;
            if (d > 0x100000) {
                d -= 0x100000;
            } else {
                d /= 16;
            }
        }
        if (d) {
            if (k != 0x1000) {
                d = MULSHIFT(d, k, 12);
            }
            if (d) {
                int big, l;

                r = 1;
                v->vy = y + d;
                l = VecLength64(v);
                big = l ? (f || l > len + 0x2000) : 0;
                if (big) {
                    VecScaleToLength(v, len, 24);
                    if (b->m_speed > 0x5000) {
                        int t = d >> 5;

                        t = 0x1000 - t / b->m_motor->m_168;

                        if (t < 0xC00) {
                            t = 0xC00;
                        }
                        {
                            int vy = v->vy;

                            VecMulFix(v, t);
                            v->vy = vy;
                        }
                    }
                }
            }
        }
    }
    return r;
}

/* The same on one wheel: v's vertical part eased towards the ground's
 * plane, by less off the road. 1 when it changed. */
int MotoFollowGround1(CobjetMotoHumain *b, Vector3 *v, Vector3 n) {
    int r = 0;
    int len, d;

    if (VecDotShift(v, &n, 17)) {
        len = VecLength64(v);
        d = 0;
        if (n.vy) {
            d = -MathShlDiv(MULSHIFT(v->vx, n.vx, 12) + MULSHIFT(v->vz, n.vz, 12), 12, n.vy);
        }
        d -= v->vy;
        if (b->m_offRoad) {
            d /= 16;
        } else if (d > 0) {
            if (d > 0x100000) {
                d -= 0x100000;
            } else if (d > 0x10000) {
                d /= 5;
            } else {
                d >>= 6;
            }
        } else if (d < -0x60000) {
            d = -0x60000;
        } else if (d < -0x10000) {
            d /= 2;
        } else {
            d /= 64;
        }
        if (d) {
            v->vy += d;
            if (VecLength64(v) > 0x20000) {
                VecScaleToLength(v, len, 25);
            }
            r = 1;
        }
    }
    return r;
}

// The rate's old value saved before the rate is computed: with the store in
// between, the channel's value is read again after its test, as the original.
void func_8002D3C0(CobjetMotoHumain *b, int a, int c) {
    if (b->m_58) {
        int old, on, s;
        u8 k;

        b->m_534.m_08 = 0x428;
        b->m_534.m_0C = 0x249;
        on = (b->m_state->m_00 & 0x200) != 0;
        old = b->m_534.m_00;
        if (on && c && a < 63) {
            on = 0;
        }
        k = b->m_58;
        if ((u32)(k - 1) < 2 && b->m_braking) {
            if (b->m_frontNormal.vy < 0xF80 || b->m_rearNormal.vy < 0xF80) {
                b->m_415 = 1;
            }
            if ((s8)k == 1 && b->m_speed <= 0xEFFF) {
                b->m_415 = 0;
            }
        }
        if (b->m_415) {
            on = 1;
        }
        if (b->m_state->m_onGround) {
            if (on && (!b->m_550 || (b->m_550 == 2 && b->m_554 > 0 && b->m_554 - b->m_55C < 0))) {
                b->m_550 = 1;
            }
            if (b->m_550 == 1) {
                if (on) {
                    if (b->m_415 && b->m_speed <= 0x7FFF) {
                        b->m_550 = 3;
                        b->m_415 = 0;
                    } else {
                        b->m_534.m_0C = 0x400;
                        b->m_534.m_08 = 0x451;
                        b->m_534.m_04 = 0;
                        func_8006BBC4(&b->m_534, b->m_frameMs);
                    }
                    if (b->m_415 && b->m_534.m_00 < 33) {
                        b->m_534.m_00 = 0;
                        b->m_550 = 2;
                        b->m_415 = 0;
                    }
                } else {
                    b->m_550 = 2;
                }
            }
            if (b->m_550 == 3) {
                b->m_534.m_0C = 0x100;
                b->m_534.m_08 = 0x333;
                b->m_534.m_04 = 0x1000;
                func_8006BBC4(&b->m_534, b->m_frameMs);
            } else if (b->m_550 == 2) {
                b->m_534.m_0C = 0x400;
                b->m_534.m_08 = 0x451;
                b->m_534.m_04 = 0x1000;
                func_8006BBC4(&b->m_534, b->m_frameMs);
            }
        } else {
            b->m_534.m_0C = 0x400;
            b->m_534.m_08 = 0x451;
            b->m_550 = 2;
            b->m_534.m_04 = 0x1000;
            func_8006BBC4(&b->m_534, b->m_frameMs);
        }
        if ((u32)(b->m_550 - 2) < 2 && b->m_534.m_00 > 0xFE0) {
            b->m_534.m_00 = 0x1000;
            b->m_550 = 0;
        }
        b->m_55C = b->m_554;
        s = ((b->m_534.m_00 - old) << 12) / b->m_dt;
        b->m_554 = s;
        if (b->m_state->m_onGround) {
            b->m_410 = 0;
            if (!b->m_nextState->m_onGround) {
                if (s) {
                    b->m_558 = s;
                } else if (b->m_58 == 2) {
                    b->m_410 = 1;
                }
                b->m_415 = 0;
            }
        }
    }
}

/* The old chunk_14 (docs/source_files.md) */

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-15-langimg-chunk14.md). */

extern "C" {
void VecScaleToLength(Vector3 *v, int len, int shift);
void PlaneY(Vector3 *v, Vector3 n);
Vector3 *VecPerpY_14(Vector3 *out, Vector3 *in) asm("VecPerpY");
void VecTurnSide(Vector3 *v, int shift, int a, int b);
int abs(int x);
int sprintf(char *s, const char *f, ...);
void HudListRemoveId(void *c, int id);
// A line of text shown for a while (chunk_44's)
struct Text14 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x34];
    int m_3C;
    u8 m_40[4];
    int m_44;
    u8 m_48[2];
    short m_4A;
};
Text14 *HudListAddText(void *c, int a, char *s, int d, int e, int f, int g);
// Its settings
struct Opts14 {
    u8 m_00[0x110];
    int m_110;
};
extern Opts14 *gGameStatePtr;
extern void *gHud;
extern int gGameMode;
extern char D_800D4798; // the sign, then the text

void MotoShowLandingSpeed(CobjetMotoHumain *b, int v);
void MotoLanding(CobjetMotoHumain *b, int a1, int a2);
void MotoUpdateSpeed(CobjetMotoHumain *b);
int MotoFollowGround(CobjetMotoHumain *b, Vector3 *v, Vector3 n, int k, int f);
int MotoFollowGround1(CobjetMotoHumain *b, Vector3 *v, Vector3 n);
void func_8002D3C0(CobjetMotoHumain *b, int a, int c);
int func_80063A04(CobjetMotoHumain *b);
int func_80063A30(CobjetMotoHumain *b);
int func_80051578(RaceEntry *o);
extern int D_800D5F30;
int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m);
void MotoSetForwardSpeed(CobjetMotoHumain *b, int v);
void func_8002E7EC(CobjetMotoHumain *b);
void MotoGroundAxes(CobjetMotoHumain *b, Vector3 *a, Vector3 *c);
void func_8002E984(CobjetMotoHumain *b, int *p, int k);
void MotoVelocityStep(CobjetMotoHumain *b);
void MotoAccelPitch(CobjetMotoHumain *b);
}

static inline void VecCopyL_14(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecZero_12c(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// Small values (within 1310) cut to 0
static inline int DeadZone14(int x) {
    return x < -1310 ? x : x < 1311 ? 0 : x;
}

/* A landing's speed gained or lost, v (m/s in 4.12, below 0 lost), shown
 * on the bike's screen as "+n" in green or "-n" in red, in the units
 * chosen, when it's big enough (not in some modes). It reads m_43, the
 * race's index, which the race entry passed for b has at the same place. */
void MotoShowLandingSpeed(CobjetMotoHumain *b, int v) {
    CModuleMr3 *g = gRace;
    int k = b->m_43;

    if (!g->m_304 && gGameMode != 2 && gGameMode && g && k != -1) {
        char sign = '+';
        int col = 0xFF00;
        int n;

        if (v < 0) {
            v = -v;
            col = 0xFF;
            sign = '-';
        }
        D_800D4798 = sign;
        n = SpeedInUnits(v);
        if (gGameStatePtr->m_110) {
            if (n < 6) {
                return;
            }
            sprintf(&D_800D4798 + 1, "%d KMH", n);
        } else if (n >= 4) {
            sprintf(&D_800D4798 + 1, "%d MPH", n);
        }
        if (n >= 6) {
            Text14 *t;

            HudListRemoveId(gHud, k + 1);
            t = HudListAddText(gHud, gRace->m_C4[k], &D_800D4798, 0x800000, 0x38, col, k + 1);
            if (t) {
                t->m_4A = 18;
                t->m_3C = 16;
                t->m_04 = 2000;
                t->m_44 = 2;
            }
        }
    }
}

static inline void SVecZero_12c(SVECTOR *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

/* The bike's state on the ground stepped: its landing measured (the
 * fall's slope at 0x50C, the shake at 0x5E), whether it crashes (0x187
 * of its owner: -1 or -2), the lean at 0x42A from the landing's slope,
 * then func_8002D3C0, and on the ground the suspension's grip handed to
 * MotoFollowGround (on both wheels) or MotoFollowGround1 (on one). The wheels'
 * fractions: the first in a variable of its own (q, so that it stays
 * local to the block) and each divisor in its own (t, u). The m_58 == 2
 * test's constant is a local set just before the velocity's address
 * (v): it is then loaded ahead of m_58 and gets the original's $a1, and
 * v stays right after the second division (the halving's sra goes in
 * the test's delay slot). The second argument is copied into a local
 * for func_8002D3C0 (the two arguments' saved registers come out as the
 * original's). The second normal's sum is in a block of its own, so its
 * address is taken after the call (an inline's parameter would be
 * computed before it and kept in $s0), with an unused vector before it
 * so that it lands at 0x40, past the 0x30 the argument copy for
 * MotoFollowGround1 takes again. */
void MotoLanding(CobjetMotoHumain *b, int a1, int a2) {
    Vector3 n;
    MotoState *m, *m2;
    Motor *mo;
    int c2 = a2;

    if (!b->m_58) {
        int s;

        if ((s = func_80063A04(b)) < 4 && s > 0) {
            if (b->m_3A8 < 301) {
                b->m_3A5 = 1;
            } else {
                b->m_3A5 = 0;
            }
        } else if (b->m_state->m_onGround) {
            if (b->m_3A5 && b->m_29A) {
                b->m_29A = 300;
            }
            b->m_3A8 = 0;
            b->m_3A5 = 0;
        }
        if (b->m_speed < b->m_topSpeed / 3) {
            b->m_3A5 = 0;
        }
        b->m_3A8 += b->m_frameMs;
    }
    m = b->m_nextState;
    b->m_144 = 0;
    if (m->m_frontDown && m->m_backDown) {
        m->m_onGround = 1;
    } else if (m->m_frontDown || m->m_backDown) {
        m->m_onGround = 1;
    } else {
        m->m_onGround = 0;
    }
    if (!b->m_nextState->m_onGround) {
        if (b->m_state->m_onGround && b->m_lastState->m_onGround) {
            b->m_airTime = 0;
        }
        b->m_airTime += b->m_frameMs;
        if (!b->m_nextState->m_onGround) {
            goto done;
        }
    }
    {
        int on = 0;
        int k = -1;
        int lim3;

        if (!b->m_state->m_onGround) {
            b->m_43C = 1;
            b->m_438 = 0;
            b->m_groundTime = 0;
            if (b->m_speed) {
                b->m_50C = ((b->m_velocity.vy >> 5) << 12) / b->m_speed;
            } else {
                b->m_50C = 0;
            }
            if (b->m_58) {
                b->m_508 = b->m_3B4;
                if (b->m_508 < -0xE66 && b->m_velocity.vy < -0xA0000 && b->m_airTime > 300) {
                    on = 1;
                    k = -2;
                }
            }
        }
        if (b->m_43C && b->m_nextState->m_frontDown && b->m_nextState->m_backDown) {
            int x;
            u8 kind;

            b->m_43C = 0;
            b->m_groundTime = 0;
            if (b->m_airTime > 200) {
                b->m_5B = 1;
            }
            x = abs(b->m_50C) * (b->m_speed / 4096) / 8 * 255 / 4096;
            if (x > 255) {
                x = 255;
            }
            b->m_5E = x;
            kind = b->m_58;
            b->m_514 = 0;
            b->m_510 = 0;
            b->m_landingLoss = 0;
            if (b->m_58 && b->m_58 != 3) {
                int d = b->m_pitch - b->m_508;
                int t = b->m_438 + b->m_frameMs;
                int r = d * 1000 / t;
                int lim2;

                int lim = 15000;

                if (!D_800D5F30) {
                    lim = 27000;
                }
                Motor *mo1 = b->m_motor;

                if (mo1->m_16C && !mo1->m_config.m_setups[mo1->m_setup].m_suspension) {
                    lim += 10000;
                    d -= d / 5;
                }
                if ((s8)kind == 1) {
                    lim += 12000;
                }
                if (abs(r) > lim || d < -0xE10) {
                    on = 1;
                    k = -1;
                } else if (d > 0xA28) {
                    on = 1;
                    k = -2;
                }
                if (!on) {
                    Vector3 sum;

                    VecAddToV(&sum, &b->m_frontNormal, &b->m_rearNormal);
                    VecCopyL_14(&n, &sum);
                    VecSetLength(&n, 12);
                    if (n.vy > 0xFE0 && abs(b->m_frontGroundY - b->m_rearGroundY) < 0x4000) {
                        int ad = abs(d);

                        if (ad > 400) {
                            int dv = 0xC80;

                            if (d > 0) {
                                dv = 0x898;
                            }
                            b->m_landingLoss = ((ad - 400) << 11) / dv;
                            b->m_landingLoss = b->m_landingLoss < 0       ? 0
                                               : b->m_landingLoss > 0x800 ? 0x800
                                                                          : b->m_landingLoss;
                        }
                    } else if (b->m_pitch > 0 || b->m_frontGroundY < b->m_rearGroundY) {
                        if (b->m_throttleHeld && b->m_airTime > 200) {
                            b->m_landingLoss = -abs(b->m_pitch);
                            b->m_landingLoss = b->m_landingLoss < -0x1000 ? -0x1000
                                               : b->m_landingLoss > 0     ? 0
                                                                          : b->m_landingLoss;
                        }
                    } else if (b->m_pitch < 0 && b->m_airTime > 200) {
                        int t = b->m_50C + b->m_pitch;

                        b->m_landingLoss = abs(t) / 2 + abs(d * t / 2) / 4096;
                        b->m_landingLoss = b->m_landingLoss < 0       ? 0
                                           : b->m_landingLoss > 0x800 ? 0x800
                                                                      : b->m_landingLoss;
                    }
                    if (b->m_58 == 1) {
                        b->m_landingLoss /= 8;
                    }
                    if (b->m_landingLoss < 0) {
                        b->m_514 = -b->m_landingLoss * 2;
                    } else {
                        b->m_510 = b->m_landingLoss * 2;
                    }
                }
                lim2 = 1000;
                if (b->m_speed) {
                    lim2 = 6000 / b->m_speed / 4096;
                }
                lim2 = lim2 < 180 ? 180 : lim2 > 1000 ? 1000 : lim2;
                if (b->m_airTime < lim2) {
                    on = 0;
                }
            }
            if (gRace->m_race->m_10->m_state == 5 &&
                (b->m_frontWheel.vy < 0x3333 || b->m_rearWheel.vy < 0x3333) && b->m_airTime > 180) {
                on = 1;
                k = VecDotShift(&b->m_velocity, &b->m_330, 26) > 0 ? -1 : -2;
                if (!b->m_52A || (func_80063A04(b) != 6 && func_80063A30(b) != 6) ||
                    func_80051578(b->m_54)) {
                    on = 0;
                }
            }
        }
        lim3 = b->m_58 == 3 ? 2000 : 3000;
        if (on) {
            if ((u32)b->m_sinceCrash < (u32)lim3) {
                on = 0;
            }
            if (on) {
                b->m_43C = 0;
                b->m_groundTime = 0;
                SVecZero_12c((SVECTOR *)&n);
                b->m_54->m_187 = k;
            }
        }
        if (b->m_43C) {
            b->m_438 += b->m_frameMs;
        } else {
            b->m_groundTime += b->m_frameMs;
            if (b->m_groundTime < 0) {
                b->m_groundTime = 0;
            }
        }
    }
done:
    func_8002D3C0(b, a1, c2);
    m2 = b->m_nextState;
    if (m2->m_frontDown && m2->m_backDown) {
        if (b->m_58) {
            Vector3 *v;
            int h, f, g, r, t, q, u;

            {
                Vector3 unused, s;

                VecAddToV(&s, &b->m_frontNormal, &b->m_rearNormal);
                VecCopyL_14(&n, &s);
            }
            VecSetLength(&n, 12);
            mo = b->m_motor;
            t = mo->m_AC - mo->m_C0 - mo->m_BC;
            q = ((b->m_nextState->m_frontTravel - mo->m_BC) << 12) / t;
            u = mo->m_B0 - mo->m_C8 - mo->m_C4;
            r = ((b->m_nextState->m_backTravel - mo->m_C4) << 12) / u;
            int two = 2;
            v = &b->m_velocity;
            q = 0x1000 - q;
            r = 0x1000 - r;
            h = (r + q) / 2;
            if (b->m_58 == two) {
                g = 0x1000;
                if (mo->m_16C) {
                    if (gGameMode == 4) {
                        g = 0x4CC;
                    } else {
                        int e = mo->m_config.m_setups[mo->m_setup].m_suspension;

                        if (!e) {
                            g = 0x800;
                        } else if (e == 1) {
                            g = 0x666;
                        } else {
                            g = 0x4CC;
                        }
                    }
                }
                if (b->m_speed < 0x6000 || h < 0xC00) {
                    h = 0;
                } else {
                    h = (h - 0xC00) * 4;
                    if (g < h) {
                        h = g;
                    }
                }
            } else {
                h += 0x800;
                h = h < 0 ? 0 : h > 0x1000 ? 0x1000 : h;
                if (b->m_groundTime < 200 || n.vy > 0xF80) {
                    h = 0x80;
                }
            }
            if (b->m_415 && h > 0xAAA) {
                h = 0xAAA;
            }
            f = h < 0 ? 0 : h > 0x1000 ? 0x1000 : h;
            if (MotoFollowGround(b, v, n, f, 0)) {
                MotoUpdateSpeed(b);
            }
            if (b->m_groundTime < 400 && !b->m_54->m_187) {
                int a, t;

                if (b->m_3A4 && b->m_speed) {
                    b->m_3A4 = 0;
                    b->m_landingLoss -= 0x1666000 / b->m_speed;
                }
                a = b->m_landingLoss;
                if (a <= 0) {
                    t = b->m_speed * -a / 4096;
                    if (t >= 2) {
                        MotoShowLandingSpeed((CobjetMotoHumain *)b->m_54, t);
                    }
                } else {
                    t = b->m_speed * a / 4096;
                    if (t >= 3) {
                        MotoShowLandingSpeed((CobjetMotoHumain *)b->m_54, -t);
                    }
                }
                if (b->m_landingLoss) {
                    VecMulFix(v, 0x1000 - b->m_landingLoss);
                    b->m_landingLoss = 0;
                    MotoUpdateSpeed(b);
                }
            } else {
                b->m_landingLoss = 0;
            }
        } else if (b->m_speed > 0) {
            Vector3 *p = &b->m_frontNormal;
            Vector3 *v = &b->m_velocity;
            int d = VecDotShift(p, v, 17);
            Vector3 *q = &b->m_rearNormal;

            if (VecDotShift(q, v, 17) < d) {
                VecCopyL_14(&n, p);
            } else {
                VecCopyL_14(&n, q);
            }
            if (MotoFollowGround1(b, v, n)) {
                MotoUpdateSpeed(b);
            }
        }
    }
    VecCopyL_14(&b->m_FC, &b->m_3B8);
}

void MotoUpdateSpeed(CobjetMotoHumain *b) {
    Vector3 *v;

    b->m_velocity.vx = DeadZone14(b->m_velocity.vx);
    b->m_velocity.vy = DeadZone14(b->m_velocity.vy);
    b->m_velocity.vz = DeadZone14(b->m_velocity.vz);
    v = &b->m_velocity;
    b->m_speed = VecLength(v) >> 5;
    if ((b->m_lastState->m_onGround || b->m_state->m_onGround) && b->m_topSpeed < b->m_speed) {
        b->m_speed = b->m_topSpeed;
        VecScaleToLength(v, abs(b->m_topSpeed << 5), 24);
    }
    if (b->m_speed) {
        b->m_fwdSpeedValid = 0;
    } else {
        MotoSetForwardSpeed(b, 0);
        b->m_fwdSpeedValid = 1;
        VecZero_12c(&b->m_velocity);
    }
}

int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m) {
    Vector3 h, n;
    int d;

    if (!m) {
        if (b->m_fwdSpeedValid) {
            return b->m_fwdSpeed;
        }
        m = b->m_state;
    }
    if (!b->m_speed) {
        b->m_fwdSpeedValid = 1;
        return 0;
    }
    h = b->m_33C;
    VecShr(&h, 14);
    if (m->m_onGround) {
        if (m->m_backDown) {
            VecCopyL_14(&n, &b->m_rearNormal);
        } else if (m->m_frontDown) {
            VecCopyL_14(&n, &b->m_frontNormal);
        }
        PlaneY(&h, n);
        VecSetLength64(&h, 12);
    }
    b->m_fwdSpeed = d = VecDotShift(&b->m_velocity, &h, 12) >> 5;
    b->m_fwdSpeedValid = 1;
    if (b->m_speed < abs(d)) {
        if (d < 0) {
            b->m_fwdSpeed = -b->m_speed;
        } else {
            b->m_fwdSpeed = b->m_speed;
        }
    }
    return b->m_fwdSpeed;
}

void MotoSetForwardSpeed(CobjetMotoHumain *b, int v) {
    b->m_fwdSpeed = v;
}

void func_8002E7EC(CobjetMotoHumain *b) {
    VecCopyL_14(&b->m_354, &b->m_330);
    if ((u32)((u8)b->m_58 - 1) < 2 && b->m_CC) {
        VecTurnSide(&b->m_354, 26, b->m_CC, 12);
    }
}

// The two axes along the ground the velocity is split on (MotoVelocityStep): for
// the second and third motor kinds from the heading, otherwise m_33C and m_348
void MotoGroundAxes(CobjetMotoHumain *b, Vector3 *a, Vector3 *c) {
    if ((u32)((u8)b->m_58 - 1) < 2) {
        Vector3 h, u, w;
        Vector3 *pw = &w;
        Vector3 *pu = &u;

        h = b->m_330;
        VecCopyL_14(a, &h);
        VecPerpY_14(pw, a);
        VecNegTo(pu, pw);
        VecSetLength64(pu, 26);
        VecCrossShiftCall(pw, pu, a, 26);
        VecCopyL_14(c, &w);
        VecSetLength64(c, 26);
    } else {
        VecCopyL_14(a, &b->m_33C);
        VecCopyL_14(c, &b->m_348);
    }
}

/* The value at p brought towards 0 by k, scaled by how far the heading's
 * side is from the vector between 0x254 and 0x260 (their dot product);
 * past 0 it stops there. Each new value is stored and tested in one
 * statement (`t = *p = ...`), as the original keeps it in one register. */
void func_8002E984(CobjetMotoHumain *b, int *p, int k) {
    Vector3 a, d;
    int dot, v, t;

    a.vy = 0;
    a.vx = b->m_330.vz;
    a.vz = -b->m_330.vx;
    VecAddToV(&d, &b->m_frontNormal, &b->m_rearNormal);
    VecSetLength(&d, 12);
    dot = VecDotShift(&a, &d, 26);
    v = *p;
    if (v > 0) {
        if (dot >= 0) {
            t = *p = v - MULSHIFT(abs(k), 0x1000 - dot / 2, 12);
            if (t < 0) {
                *p = 0;
            }
        } else {
            t = *p = v - abs(k);
            if (t < 0) {
                *p = 0;
            }
            if (*p) {
                *p -= MULSHIFT(*p, dot * dot / 4096, 12);
            }
        }
    } else if (v < 0) {
        if (dot <= 0) {
            t = *p = v + MULSHIFT(abs(k), dot / 2 + 0x1000, 12);
            if (t > 0) {
                *p = 0;
            }
        } else {
            t = *p = v + abs(k);
            if (t > 0) {
                *p = 0;
            }
            if (*p) {
                *p -= MULSHIFT(*p, dot * dot / 4096, 12);
            }
        }
    }
}

/* The bike's velocity (0x2A0) stepped: the force (m_force) added (scaled
 * by the motor's value at 0x148 and the mass at 0x298). In the air only
 * the speed is brought down by the drag at 0x308; on the ground the
 * velocity is split along the two ground axes (MotoGroundAxes) and the
 * normal, each part brought towards 0 by the drag (m_drag) and
 * capped, the frame's turn (m_yawStep) turning some of each part along the others,
 * and the parts added back together. Then the change from the last step
 * (0x2AC) along the heading gives 0x0F4. `pt` only for the final sum: as
 * a pointer set before the two additions it takes $s0, and `&s` $s1, as
 * the original's. */
void MotoVelocityStep(CobjetMotoHumain *b) {
    Vector3 f, a, c, pa, pc, n, pn, t, s;
    int dn;
    int k = b->m_motor->m_mass * 1000;
    int q = k / b->m_frameMs;
    Vector3 *v;

    f.vx = MathShlDiv(b->m_force.vx * b->m_frameMs, 17, k);
    f.vy = (b->m_force.vy << 14) / q * 8;
    f.vz = MathShlDiv(b->m_force.vz * b->m_frameMs, 17, k);
    v = &b->m_velocity;
    VecAdd(v, &f);
    if (!b->m_state->m_onGround) {
        MotoUpdateSpeed(b);
        f.vz = (b->m_drag.vz << 12) / q;
        if (b->m_speed > 0) {
            b->m_speed -= f.vz;
            if (b->m_speed < 0) {
                b->m_speed = 0;
            }
        } else if (b->m_speed < 0) {
            b->m_speed += f.vz;
            if (b->m_speed > 0) {
                b->m_speed = 0;
            }
        }
        VecScaleToLength(v, abs(b->m_speed << 5), 24);
    } else {
        int da, dc, on;
        Vector3 *pt;

        VecZero_12c(&a);
        VecZero_12c(&c);
        MotoGroundAxes(b, &a, &c);
        da = VecDotShift(v, &a, 26);
        pa = a;
        VecMulShift(&pa, da, 26);
        dc = VecDotShift(v, &c, 26);
        pc = c;
        VecMulShift(&pc, dc, 26);
        VecCrossShiftCall(&n, &c, &a, 26);
        dn = VecDotShift(v, &n, 26);
        pn = n;
        VecMulShift(&pn, dn, 26);
        f.vx = MathShlDiv(b->m_drag.vx, 17, q);
        f.vy = 0;
        f.vz = MathShlDiv(b->m_drag.vz, 17, q);
        if (da > 0) {
            da -= abs(f.vz);
            if (da < 0) {
                da = 0;
            }
        } else if (da < 0) {
            da += abs(f.vz);
            if (da > 0) {
                da = 0;
            }
        }
        if (b->m_58) {
            func_8002E984(b, &dn, f.vx);
        } else if (dn > 0) {
            dn -= abs(f.vx);
            if (dn < 0) {
                dn = 0;
            }
        } else if (dn < 0) {
            dn += abs(f.vx);
            if (dn > 0) {
                dn = 0;
            }
        }
        if (b->m_state->m_frontDown && b->m_state->m_backDown) {
            if (b->m_2B8 << 5 < da) {
                da = b->m_2B8 << 5;
            }
            if (b->m_topSpeed << 5 < dn) {
                dn = b->m_topSpeed << 5;
            }
        }
        if (b->m_40F) {
            if (b->m_420 < 0) {
                b->m_420 = da;
                if (da > 0x120000) {
                    b->m_420 = 0x120000;
                }
            } else if (da < b->m_420 || (b->m_420 < 0x80000 && b->m_420 < da)) {
                b->m_420 = da;
            }
            if (b->m_420 < 0x60000) {
                b->m_420 = 0x60000;
            }
            if (b->m_420 < da) {
                da -= (da - b->m_420) / 3;
            }
        } else {
            b->m_420 = -1;
        }
        VecCopyL_14(&pa, &a);
        VecMulShift(&pa, da, 26);
        on = 0;
        if (!b->m_40D && (b->m_58 != 1 || b->m_speed <= 0xA000)) {
            on = 1;
        }
        if (b->m_speed > 0x1000) {
            on = 1;
        }
        if (on && b->m_yawStep) {
            int m = MULSHIFT(da, b->m_yawStep, 16);

            if (m) {
                t = n;
                VecMulShift(&t, m, 26);
                VecAdd(&pa, &t);
                VecScaleToLength(&pa, abs(da), 26);
            }
        }
        VecCopyL_14(&pn, &n);
        VecMulShift(&pn, dn, 26);
        if ((b->m_motor->m_20 & 8 || b->m_58 == 1) && on && b->m_yawStep &&
            abs(b->m_slide) < 0x851) {
            int m = MULSHIFT(dn, b->m_yawStep, 16);

            if (m) {
                VecNegTo(&t, &a);
                VecMulShift(&t, m, 26);
                VecAdd(&pn, &t);
                VecScaleToLength(&pn, abs(dn), 26);
            }
        }
        pt = &t;
        VecAddToV(&s, &pa, &pn);
        VecAddToV(pt, &s, &pc);
        VecCopyL_14(&b->m_velocity, &t);
    }
    MotoUpdateSpeed(b);
    VecSubTo(&a, v, &b->m_2AC);
    c = b->m_330;
    VecShr(&c, 14);
    b->m_accel = VecDotShift(&c, &a, 17);
    b->m_accel = (b->m_accel << 12) / b->m_dt;
    VecCopyL_14(&b->m_2AC, &b->m_velocity);
}

/* On the ground, the acceleration's torque on the pitch: the acceleration
 * (capped, halved slowing without the front wheel down), with the
 * motor's m_48 added for the boost, times the mass and half the motor's
 * m_14A (less off the road, or a third when steering for the other kinds). */
void MotoAccelPitch(CobjetMotoHumain *b) {
    if (b->m_state->m_onGround) {
        int f = b->m_accel;
        int o = f;
        int p;
        short h;

        if (!b->m_58 && !b->m_state->m_frontDown && f < 0) {
            f /= 2;
        }
        if (f > 0x64000) {
            f = 0x64000;
        }
        if (f < -0x64000) {
            f = -0x64000;
        }
        if (!b->m_offRoad && b->m_speed > 0x1000 && b->m_boost && o < b->m_motor->m_48 &&
            gRace->m_race->m_10->m_state != 7) {
            f += b->m_motor->m_48;
        }
        h = b->m_motor->m_14A / 2;
        p = f * b->m_motor->m_mass;
        if (!b->m_58) {
            if (b->m_offRoad) {
                h /= 2;
            }
        } else if (b->m_3F7) {
            p /= 3;
        }
        b->m_pitchTorque.vx -= MULSHIFT(p, h, 24);
    }
}

/* After the file's data: a word nothing reads, then CobjetMotoHumain's vtable
 * (0x800C4D5C), whose constructor and destructor are chunk_09's: chunk_09 to
 * chunk_14 look like one file, its vtable at the end. */
extern "C" {
void func_8006347C();
int D_800C4D5C = 0;
VtEntry gMotoHumainVtable_def[3] __asm__("_vt.16CobjetMotoHumain") = {
    VT_NONE,
    VT_FUNC(MotoHumainDelete),
    VT_FUNC(func_8006347C),
};
}

/* The old chunk_15 (docs/source_files.md) */

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-16-langimg-chunk15.md). */

extern "C" {
void VecScaleToLength(Vector3 *v, int len, int shift);
void MotoUpdateSpeed(CobjetMotoHumain *b);
int func_8006BBC4(AnimChan *c, int dt);
int func_80063A04(CobjetMotoHumain *b);
int func_80063A30(CobjetMotoHumain *b);
extern int gGameTrack;
int abs(int x);
void MotoImpactSpin_12c(CobjetMotoHumain *b, int a, int c) asm("MotoImpactSpin");

void MotoSuspensionPitch(CobjetMotoHumain *b);
void func_8002FF34(void);
void MotoSurfaceGrip(CobjetMotoHumain *b);
void MotoSteerAnalog(CobjetMotoHumain *b, int x, int f);
int MotoWobble(CobjetMotoHumain *b);
void MotoSteerDigital(CobjetMotoHumain *b, int x, int f);
void func_8002FBA4(CobjetMotoHumain *b);
void MotoPitchStep(CobjetMotoHumain *b);
void MotoLimitStep(CobjetMotoHumain *b);
void MotoSetHitVelocity(CobjetMotoHumain *b, Vector3 *p, int f);
void MotoSetFrameTime(CobjetMotoHumain *b, short v);
int MotoOffRoad(CobjetMotoHumain *b);
void MotoTurnReset(CobjetMotoHumain *b);
}

// The rider's model: its parts' angles and the body's offset
struct Model15 {
    u8 m_00[0x94];
    SVECTOR m_94;
    u8 m_9C[0x9F8];
    SVECTOR m_A94;
    u8 m_A9C[0x8C];
    Vector3 m_B28;
    u8 m_B34[0x60];
    SVECTOR m_B94;
    u8 m_B9C[0x78];
    SVECTOR m_C14;
};
struct Rider15 {
    u8 m_00[0x330];
    Model15 *m_330;
};

extern "C" {
void MotoPoseParts(CobjetMotoHumain *b, Rider15 *r, int draw);
int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m);
}

// Radians in 4.12 to the game's angle units
#define ANG15(x) (((x) << 12) / 0x6488)

static inline void SetVec15(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void SetSV15(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void VecCopy15(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

// A matrix's translation set, all three loads first
static inline void SetTrans_12c(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void VecCopyL_15(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// MULSHIFT with its result written into d (the same instructions, the
// same constraints): MULSHIFT_TO15(p, p, ...) gives the early-clobber output
// its input's pseudo, so reload moves it through a spill register and copies
// it back, the original's `or $s0` / `addu $v0, $s0, $zero` (group D86)
#define MULSHIFT_TO15(d, a, b, s) \
    ({ \
        int t_; \
        __asm__ volatile("mult\t%2, %3\n\t" \
                         "ori %1, $0, 32\n\t" \
                         "sub %1, %1, %4\n\t" \
                         "mfhi %0\n\t" \
                         "sllv %0, %0, %1\n\t" \
                         "mflo %1\n\t" \
                         "srlv %1, %1, %4\n\t" \
                         "or %0, %0, %1" \
                         : "=&r"(d), "=&r"(t_) \
                         : "r"(a), "r"(b), "r"(s)); \
    })
/* The suspension's pitch: the two wheels' heights' difference (in the
 * motor's wheelbase, kept within +-0xC00) and the pitch asked for (by the
 * motor's kind, the bike's state and the race's) share the bike's weight
 * between the wheels; each wheel on the ground pushes its spring (its
 * stiffness and damping, raised by the tuning entry) into the forces at
 * m_pitchDamping and m_pitchTorque. */
void MotoSuspensionPitch(CobjetMotoHumain *b) {
    Motor *m = b->m_motor;
    int c, g, w, t, k, f, x;
    int ka, kd;

    // The heights' difference goes through t, which is set again below: one
    // variable for both makes it one pseudo with a long life, so CSE keeps it
    // (not the division's own result) and global alloc gives it the
    // original's $a2. Written as three statements, the subtraction and the
    // shift go into it too and the shift left into a temporary ($v0).
    t = b->m_frontWheel.vy - b->m_rearWheel.vy;
    t >>= 5;
    t = (t << 12) / m->m_14C;
    c = t < -0xC00 ? -0xC00 : t > 0xC00 ? 0xC00 : t;
    if (!b->m_nextState->m_frontDown && !b->m_nextState->m_backDown) {
        return;
    }
    g = m->m_mass * 98 / 10;
    w = m->m_14E * 1000;
    w /= b->m_frameMs;
    if (b->m_58 == 3) {
        k = 0x1000 - abs(c) / 2;
    } else {
        k = 0x1000 - abs(c);
    }
    g = g * k / 4096;
    t = 0;
    if (b->m_58 == 3) {
        if (b->m_braking && b->m_speed > 0x1000) {
            t = -0x199;
        } else if (b->m_boost) {
            t = -0x666 - b->m_pitch;
            if (t >= 0x19A) {
                t = 0x199;
            }
        }
        if (b->m_554 > 0) {
            t = 0;
        }
        t = t < -0x999 ? -0x999 : t > 0x999 ? 0x999 : t;
    } else if (!b->m_58) {
        if (b->m_nextState->m_frontDown != b->m_nextState->m_backDown &&
            (b->m_braking || b->m_offRoad) && b->m_speed > 0x2000) {
            t = -0x800;
        } else if (b->m_boost && !*(s8 *)&b->m_4D8) {
            t = -0x599 - b->m_pitch * 2 / 3;
        } else if (b->m_braking && b->m_topSpeed / 2 < b->m_speed) {
            t = -0x3D7;
        }
    } else if (b->m_nextState->m_frontDown != b->m_nextState->m_backDown && b->m_braking &&
               b->m_speed > 0x2000) {
        t = -0x4CC;
    }
    if (gRace->m_race->m_10->m_state == 7 && b->m_boost) {
        t += 0x999;
    }
    if (b->m_58 && (u32)b->m_sinceHit < 100) {
        t = b->m_58 == 1 ? 0x333 : 0x666;
    }
    t = t < -0x1000 ? -0x1000 : t > 0x1000 ? 0x1000 : t;
    f = -(g * (0x1000 - t) / 4096);
    f <<= 12;
    if (b->m_nextState->m_backDown) {
        ka = b->m_motor->m_E4;
        kd = b->m_motor->m_EC;
        x = b->m_motor->m_A8 - b->m_nextState->m_backTravel;
        x >>= 5;
        if (b->m_motor->m_16C && !b->m_58) {
            int e = b->m_motor->m_config.m_setups[b->m_motor->m_setup].m_suspension;

            if (e == 1) {
                ka += 1000;
                kd += 100;
            } else if (e == 2) {
                ka += 2000;
                kd += 200;
            }
        }
        ka *= x;
        if (b->m_nextState->m_frontDown || f + ka > 0) {
            // The travel's change read before f += ka: the add then comes
            // after the multiply, as the original's
            int v = b->m_nextState->m_backTravel - b->m_state->m_backTravel;
            f += ka;
            int p = -kd * v;
            MULSHIFT_TO15(p, p, w, 13);
            b->m_pitchDamping.vx += MULSHIFT(p, (int)b->m_motor->m_14E, 29);
        } else {
            f = 0;
        }
    }
    m = b->m_motor;
    b->m_pitchTorque.vx += MULSHIFT(f, (int)m->m_14E, 24);
    f = g * (t + 0x1000) / 4096;
    f <<= 12;
    if (b->m_nextState->m_frontDown) {
        ka = m->m_E0;
        x = m->m_A4 - b->m_nextState->m_frontTravel;
        kd = m->m_E8;
        x >>= 5;
        if (m->m_16C && !b->m_58) {
            int e = m->m_config.m_setups[m->m_setup].m_suspension;

            if (e == 1) {
                ka += 1000;
                kd += 100;
            } else if (e == 2) {
                ka += 2000;
                kd += 200;
            }
        }
        ka = -ka * x;
        if (b->m_nextState->m_backDown || f + ka < 0) {
            f += ka;
            int p = kd * (b->m_nextState->m_frontTravel - b->m_state->m_frontTravel);
            MULSHIFT_TO15(p, p, w, 13);
            b->m_pitchDamping.vx += MULSHIFT(p, (int)b->m_motor->m_14E, 29);
        } else {
            f = 0;
        }
    }
    b->m_pitchTorque.vx += MULSHIFT(f, (int)b->m_motor->m_14E, 24);
}

// The lean state at 0x48C (0 to 3) for the frame and the target each state sets at 0x498: the
// speed's share signed as the lean when a hard enough lean starts it, halved and clamped in state 2.
void func_8002FBA4(CobjetMotoHumain *b) {
    if (b->m_motor->m_20 && !b->m_58) {
        b->m_490 += b->m_frameMs;
        b->m_48D = b->m_48C;
        if (b->m_offRoad) {
            if (b->m_48D) {
                b->m_49C.m_0C = 0x800;
                b->m_49C.m_08 = 0x800;
                b->m_49C.m_04 = 0;
            }
            b->m_48C = 3;
            b->m_490 = 0;
        } else if (b->m_48D == 0 || b->m_48D == 3) {
            int go = 0;

            if (b->m_48D == 3) {
                go = 1;
                b->m_48C = 1;
                b->m_498 = b->m_lean / 3;
            } else if (b->m_48D == 0 && b->m_490 > 400 && b->m_speed > 0x1E000) {
                u8 lean = b->m_boost;

                if ((b->m_boost && !b->m_lastBoost) || (b->m_braking && !b->m_lastBraking)) {
                    int r = b->m_lean;
                    int a = abs(r);

                    if (a >= 0x734 && (!lean || a < 0x99A) && (!b->m_braking || a < 0xCCD)) {
                        int q;
                        int x;

                        go = 1;
                        q = b->m_speed / (b->m_topSpeed / 4096);
                        if (r > 0) {
                            x = q / 4;
                        } else {
                            x = -q / 4;
                        }
                        b->m_498 = x;
                        b->m_48C = 1;
                    }
                }
            }
            if (go) {
                b->m_49C.m_0C = 0x800;
                b->m_490 = 0;
                b->m_49C.m_08 = 0xE66;
                b->m_49C.m_04 = 0x1000;
            }
        } else if (b->m_48D == 1) {
            if ((!b->m_boost && !b->m_braking) || abs(b->m_49C.m_00 - b->m_49C.m_04) < 16) {
                b->m_48C = 2;
                b->m_490 = 0;
                b->m_49C.m_0C = 0xAAA;
                b->m_49C.m_08 = 0xD99;
                b->m_49C.m_04 = 0;
            }
        } else if (b->m_48D == 2) {
            if (abs(b->m_49C.m_00 - b->m_49C.m_04) < 16) {
                int go = 0;

                if (b->m_boost || b->m_braking) {
                    int h, q, c;

                    go = 1;
                    h = b->m_498 / 2;
                    b->m_498 = h;
                    q = b->m_speed / (b->m_topSpeed / 4096) / 4;
                    if (h < -q) {
                        c = -q;
                    } else if (h <= q) {
                        c = h;
                    } else {
                        c = q;
                    }
                    b->m_498 = c;
                    if (abs(c) < 0x80) {
                        go = 0;
                    }
                }
                if (go) {
                    b->m_48C = 1;
                    b->m_49C.m_0C = 0x800;
                    b->m_490 = 0;
                    b->m_49C.m_08 = 0xE66;
                    b->m_49C.m_04 = 0x1000;
                } else {
                    b->m_48C = 0;
                    b->m_490 = 0;
                    b->m_49C.m_04 = 0;
                }
            }
        }
        if ((s8)b->m_48C != b->m_48D) {
            b->m_48E = 0;
        } else {
            b->m_48E++;
        }
    }
}

void func_8002FF34(void) {
}

// The rate stops at 0 when its sign changes: written as "one of them is negative and one positive", the branches
// come out as the original's (the new value's sign first, then the old one's).
void MotoPitchStep(CobjetMotoHumain *b) {
    int i, pi;
    Motor *m;
    int k, o, n, v, d, old, lim, cross;

    func_8002FBA4(b);
    i = 0;
    pi = 0x3243F;
    b->m_3FC = (b->m_CC + b->m_3FC) / 2;
    while (b->m_yaw > pi && i < 100) {
        b->m_yaw -= pi * 2;
        i++;
    }
    while (b->m_yaw < -pi && i < 200) {
        b->m_yaw += pi * 2;
        i++;
    }
    m = b->m_motor;
    k = m->m_F4 >> 12;
    if (b->m_40F) {
        o = MULSHIFT(k, 0x666, 12);
    }
    o = b->m_pitchRate + b->m_pitchTorque.vx * b->m_dt / k;
    b->m_pitchRate = o;
    b->m_pitchRate += b->m_pitchDamping.vx * b->m_dt / (m->m_F4 >> 12);
    if ((b->m_pitchRate < 0 || o < 0) && (b->m_pitchRate > 0 || o > 0)) {
        b->m_pitchRate = 0;
    }
    v = b->m_pitchRate;
    if (v) {
        n = v < -0x14000 ? -0x14000 : v > 0x14000 ? 0x14000 : v;
        b->m_pitchRate = n;
        v = n;
    }
    d = v * b->m_frameMs / 1000;
    cross = 0;
    old = b->m_pitch;
    b->m_pitch = old + d;
    lim = 0xA0D;
    if (b->m_58 == 3) {
        lim = 0x1921;
    } else if (b->m_58 == 2) {
        lim = 0x141B;
    } else if (b->m_58) {
        lim = 0xC90;
    }
    while (b->m_pitch > lim) {
        b->m_pitch = lim;
        if (b->m_58) {
            b->m_52C[0] = 1;
        }
        if (b->m_pitchRate > 0) {
            b->m_pitchRate = 0;
        }
    }
    while (b->m_pitch < -lim) {
        b->m_pitch = -lim;
        if (b->m_58 == 3) {
            b->m_52C[1] = 1;
        }
    }
    d = b->m_pitch - old;
    if (d > 0) {
        if (old < b->m_154 && b->m_154 < b->m_pitch) {
            cross = 1;
        }
    } else if (d < 0 && !b->m_boost) {
        if (b->m_pitch < b->m_154 && b->m_154 < old) {
            cross = 1;
        }
    }
    if (b->m_nextState->m_frontDown && b->m_nextState->m_backDown && cross) {
        b->m_pitchRate = b->m_pitchRate < -0x1000  ? -0x1000
                         : b->m_pitchRate > 0x1000 ? 0x1000
                                                   : b->m_pitchRate;
    }
    if (b->m_58 == 3 && b->m_nextState->m_frontDown && !b->m_nextState->m_backDown && d > 0 &&
        b->m_rearWheel.vy > b->m_frontWheel.vy) {
        b->m_nextState->m_pos.vy += d * 32;
    }
}

// On the ground (not the first motor kind), the next state's move kept within
// this frame's step (m_step, MotoMove) and a margin
void MotoLimitStep(CobjetMotoHumain *b) {
    if (gRace->m_race->m_10->m_state != 6 && b->m_58 && b->m_nextState->m_onGround &&
        b->m_speed > 0x1000) {
        Vector3 d, e, f;
        int a;

        VecSubTo(&d, &b->m_nextState->m_pos, &b->m_state->m_pos);
        int l;

        a = (int)VecLengthSqShr(&d, 0x11);
        l = (int)VecLengthSqShr(&b->m_step, 0x14) >> 3; // signed: the original shifts with sra
        if (l + 0x80 < a) {
            l = VecLength64(&b->m_step);

            e = d;
            VecScaleToLength(&e, l >> 3, 0x11);
            VecAddToV(&f, &b->m_state->m_pos, &e);
            VecCopyL_15(&b->m_nextState->m_pos, &f);
        }
    }
}

void MotoSurfaceGrip(CobjetMotoHumain *b) {
    int k = b->m_58;

    if (k == 0) {
        int r = func_80063A30(b);
        int g = 0x1000;

        switch (r) {
        case 1:
            b->m_offRoad = 1;
            g = 0x4CC;
            break;
        case 3:
            if (gGameTrack != 8) {
                b->m_offRoad = 3;
                g = 0x333;
                break;
            }
        case 0:
        case 4:
            b->m_offRoad = 0;
            g = 0x1000;
            break;
        case 2:
        case 5:
            b->m_offRoad = 2;
            g = 0x333;
            break;
        default:
            b->m_offRoad = 0;
            break;
        }
        b->m_tractionLimit = MULSHIFT(b->m_motor->m_150 * g / 4096, b->m_motor->m_mass * 10, 12);
    } else if (k == 3) {
        int r1 = func_80063A04(b);
        int r2 = func_80063A30(b);

        b->m_offRoad = 0;
        b->m_529 = 0;
        if ((r1 == 6 || r2 == 6) && b->m_pos.vy < 0x1000) {
            b->m_529 = 1;
            b->m_530 += b->m_frameMs;
        }
        if (!b->m_529) {
            b->m_530 = 0;
            if (!b->m_52A) {
                b->m_52A = 1;
            }
        }
    } else {
        int r = func_80063A04(b);

        b->m_528 = 1;
        b->m_40F = 0;
        b->m_offRoad = 0;
        switch (r) {
        case 3:
            break;
        case 4:
            b->m_40F = 1;
            break;
        case 5:
            b->m_offRoad = 2;
            break;
        }
    }
}

/* The rider's model (0x330) posed from the bike: the body's offset at 0xB28 from the front
 * travel, and four parts' angles (0xA94 from the rear travel, 0x94 from the roll, 0xB94 and
 * 0xC14 the wheels' turns). The motor is read as b->m_motor at each use, never
 * kept in a local: GCSE then makes the reads after the draw block's stores the original's
 * reloads, and the 0xD8 read the original's copy of the first one. */
void MotoPoseParts(CobjetMotoHumain *b, Rider15 *r, int draw) {
    MotoState *m = b->m_nextState;
    int f = m->m_frontTravel;
    int a, e, g;

    if (b->m_58 == 2) {
        int lim = b->m_motor->m_AC - 0x7AE1;

        if (lim < f) {
            f = lim;
        }
        if (f < 0xA3D) {
            f = 0xA3D;
        }
    }
    f -= b->m_motor->m_B4;
    a = -b->m_motor->m_B4;
    if (f >= a) {
        if (f <= b->m_motor->m_B4) {
            a = f;
        } else {
            a = b->m_motor->m_B4;
        }
    }
    e = (a - b->m_motor->m_D8);
    e >>= 9;
    if (draw) {
        Vector3 v;

        SetVec15(&v, 0, 0, e);
        {
            Vector3 *d = &r->m_330->m_B28;

            d->vx = v.vx;
            d->vy = 0;
            d->vz = e;
        }
    }
    g = b->m_nextState->m_backTravel - b->m_motor->m_B8;
    {
        int c = -b->m_motor->m_B8;

        if (g >= c) {
            c = b->m_motor->m_B8;
            if (g <= c) {
                c = g;
            }
        }
        g = c;
    }
    if ((u8)b->m_58) {
        int h = b->m_motor->m_B8 / 2;

        if (h < g) {
            g = h;
        }
    }
    {
        int p = (b->m_motor->m_D4 - g) * b->m_motor->m_DC / 4096 >> 5;

        p = ANG15(p);
        if (draw) {
            SVECTOR s;

            SetSV15(&s, p, 0, 0);
            r->m_330->m_A94 = s;
        }
    }
    {
        int t = b->m_3FC;
        int ro;

        t = -t;
        ro = -b->m_motor->m_100;
        if (t >= ro) {
            if (t <= b->m_motor->m_100) {
                ro = t;
            } else {
                ro = b->m_motor->m_100;
            }
        }
        ro = ANG15(ro);
        if (draw) {
            SVECTOR s;

            SetSV15(&s, 0, 0, ro);
            r->m_330->m_94 = s;
        }
    }
    if (b->m_nextState->m_backDown) {
        b->m_rearWheelRate = (b->m_E4 << 8) / (b->m_motor->m_68 >> 4);
    } else if (b->m_state->m_00 & 2) {
        b->m_rearWheelRate = 0;
    }
    b->m_rearWheelAngle += b->m_rearWheelRate * b->m_dt / 4096;
    if (draw) {
        SVECTOR s;

        SetSV15(&s, ANG15(b->m_rearWheelAngle), 0, 0);
        r->m_330->m_B94 = s;
    }
    if (b->m_nextState->m_frontDown) {
        b->m_frontWheelRate = (MotoForwardSpeed(b, 0) << 8) / (b->m_motor->m_64 >> 4);
    } else if (b->m_frontWheelRate > 0) {
        b->m_frontWheelRate -= b->m_dt;
        if (b->m_frontWheelRate < 0) {
            b->m_frontWheelRate = 0;
        }
    } else if (b->m_frontWheelRate < 0) {
        b->m_frontWheelRate += b->m_dt;
        if (b->m_frontWheelRate > 0) {
            b->m_frontWheelRate = 0;
        }
    }
    b->m_frontWheelAngle += b->m_frontWheelRate * b->m_dt / 4096;
    if (draw) {
        SVECTOR s;

        SetSV15(&s, ANG15(b->m_frontWheelAngle), 0, 0);
        r->m_330->m_C14 = s;
    }
}

// The bike's speed (0x29C)
static inline int Speed15(CobjetMotoHumain *b) {
    return b->m_speed;
}

/* A bike hitting another (chunk_38's two bikes' models): its velocity
 * set to p, its position this frame redone from it, an impact's spin
 * started; m_5B and m_5D the impact and the speed it lost (0-255, the
 * pad's vibration); with f, its entry's m_187 set (it crashes). */
void MotoSetHitVelocity(CobjetMotoHumain *b, Vector3 *p, int f) {
    int old = Speed15(b);
    Vector3 u, v;
    int d;

    VecCopyL_15(&b->m_velocity, p);
    VecShl(&b->m_velocity, 5);
    MotoUpdateSpeed(b);
    VecMulTo(&v, p, b->m_dt);
    VecDivTo(&u, &v, 0x1000);
    VecShl(&u, 5);
    VecAddToV(&v, &b->m_lastState->m_pos, &u);
    VecCopyL_15(&b->m_state->m_pos, &v);
    VecCopyL_15(&b->m_pos, &b->m_state->m_pos);
    VecShr(&b->m_pos, 5);
    SetTrans_12c(b->m_34, &b->m_pos);
    MotoImpactSpin_12c(b, 0, 1);
    old -= Speed15(b);
    b->m_5B = 1;
    d = abs(old) / 8 * 255 / 4096;
    if (d > 255) {
        d = 255;
    }
    b->m_5D = d;
    if (f) {
        int k = gRace->m_race->m_10->m_state;

        if (k == 3 || k == 7 || k == 8) {
            b->m_54->m_187 = -3;
        } else {
            b->m_54->m_187 = -2;
        }
    }
}

void MotoSetFrameTime(CobjetMotoHumain *b, short v) {
    b->m_frameMs = v;
    b->m_dt = (b->m_frameMs << 12) / 1000;
    b->m_dt2 = (b->m_frameMs << 13) / 1000;
}

// Off the road (RumbleUpdate shakes the pad by the speed there)
int MotoOffRoad(CobjetMotoHumain *b) {
    return b->m_offRoad != 0;
}

// The steering's state cleared: m_turnDir along the heading, nothing steered
void MotoTurnReset(CobjetMotoHumain *b) {
    VecCopyL_15(&b->m_turnDir, &b->m_330);
    b->m_turnDir.vy = 0;
    VecSetLength64(&b->m_turnDir, 0x1A);
    b->m_steerRate = 0;
    b->m_steer = 0;
    b->m_470 = 0x1000;
    b->m_474 = 0;
    b->m_478 = 0;
    b->m_47C = 0;
    b->m_480 = 0;
    b->m_484 = 0;
    b->m_488 = 0x1000;
}

int MotoWobble(CobjetMotoHumain *b) {
    int r;

    func_8006BBC4(&b->m_wobble, b->m_frameMs);
    b->m_wobbleTime -= b->m_frameMs;
    if (b->m_wobbleTime <= 0) {
        if (b->m_wobble.m_04 > 0) {
            b->m_wobble.m_04 = -0x1000;
        } else {
            b->m_wobble.m_04 = 0x1000;
        }
        b->m_wobble.m_0C = 0x555;
        b->m_wobble.m_08 = 0xB33;
        b->m_wobbleTime = (b->m_pos.vx + b->m_pos.vz) % 1000;
    }
    r = 0;
    if (b->m_58 == 0) {
        if ((b->m_offRoad & 2) || (b->m_offRoad & 1)) {
            int k = (b->m_speed * 2) / (b->m_topSpeed / 4096);

            if (k > 0x1000) {
                k = 0x1000;
            }
            r = b->m_wobble.m_00 * k / 8192;
        } else if (b->m_braking) {
            r = b->m_wobble.m_00 * b->m_speed / b->m_topSpeed / 16;
        }
    } else if (b->m_40F) {
        r = b->m_wobble.m_00 / 3;
    } else if (b->m_groundTime < 600) {
        if (b->m_510) {
            int t = b->m_510;

            if (b->m_speed < 0x5000) {
                t = t * b->m_speed / 0x5000;
            }
            r = b->m_wobble.m_00 * t / 8192;
        }
    } else if ((u32)b->m_sinceHit < 1200) {
        r = b->m_wobble.m_00 / 8;
    } else if (b->m_58 == 1 && !b->m_braking && b->m_speed > 0x3000) {
        int k = ((b->m_speed - 0x3000) * 2) / (b->m_topSpeed / 4096);

        if (k > 0x1000) {
            k = 0x1000;
        }
        r = b->m_wobble.m_00 * k / 32768;
    }
    if (r) {
        r = MULSHIFT(r, b->m_motor->m_120, 12);
    }
    return r;
}

void MotoSteerAnalog(CobjetMotoHumain *b, int x, int f) {
    int v = (x << 12) / 127;

    if (f) {
        b->m_steerChan.m_04 = v;
        b->m_steerChan.m_00 = v;
    } else {
        b->m_steerChan.m_08 = 0x800;
        b->m_steerChan.m_0C = 0xA3D;
        if (!v) {
            b->m_steerChan.m_08 = 0xC00;
            b->m_steerChan.m_0C = 0x614;
        }
        b->m_steerChan.m_04 = v;
        func_8006BBC4(&b->m_steerChan, b->m_frameMs);
    }
    b->m_steer = MULSHIFT(b->m_steerChan.m_00, b->m_motor->m_120, 12);
}

void MotoSteerDigital(CobjetMotoHumain *b, int x, int f) {
    Motor *m = b->m_motor;
    int fl = b->m_state->m_00;
    int a = m->m_11C / 256;
    int c = m->m_114 / 256;
    int d = m->m_118 / 256;
    int v, k;

    if (f) {
        b->m_steerRate = 0;
        b->m_steer = MULSHIFT((x << 12) / 127, m->m_120, 12);
        return;
    }
    if (fl & 8) {
        if (b->m_58 != 1 || (m->m_20 & 0x10)) {
            if (b->m_steer < 0) {
                b->m_steer = -b->m_steer;
            }
        }
        k = d;
        v = b->m_steerRate + c * b->m_frameMs / 10;
        if (v < k) {
            k = v;
        }
        b->m_steerRate = k;
        v = b->m_steer + k * b->m_frameMs / 10;
        k = b->m_motor->m_120;
        if (v < k) {
            k = v;
        }
        b->m_steer = k;
    } else if (fl & 4) {
        if (b->m_58 != 1 || (m->m_20 & 0x10)) {
            if (b->m_steer > 0) {
                b->m_steer = -b->m_steer;
            }
        }
        k = d;
        v = b->m_steerRate + c * b->m_frameMs / 10;
        if (v < k) {
            k = v;
        }
        b->m_steerRate = k;
        v = b->m_steer - k * b->m_frameMs / 10;
        k = -b->m_motor->m_120;
        if (k < v) {
            k = v;
        }
        b->m_steer = k;
    } else {
        int g, q;

        if (b->m_58 == 1 && b->m_4D9) {
            b->m_steer = 0;
            return;
        }
        q = b->m_accel / 6;
        g = MULSHIFT(q, a, 12);
        if (g < a) {
            g = a;
        }
        if (b->m_454) {
            int s = b->m_speed / (b->m_topSpeed / 4096);

            if (s < 0x333) {
                g = g * (0x1000 - s) / 4096;
            } else {
                g = 0;
            }
        }
        b->m_steerRate = 0;
        if (b->m_steer > 0) {
            b->m_steer -= g * b->m_frameMs / 10;
            if (b->m_steer < 0) {
                b->m_steer = 0;
            }
        } else if (b->m_steer < 0) {
            b->m_steer += g * b->m_frameMs / 10;
            if (b->m_steer > 0) {
                b->m_steer = 0;
            }
        }
    }
}

/* The old chunk_16 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-17-langimg-chunk16.md). */

extern "C" {
void MotoUpdateSpeed(CobjetMotoHumain *b);
void func_800630D8(CobjetMotoHumain *b);
void func_80063848(CobjetMotoHumain *b, CobjetMotoHumain *s);

int func_8006BBC4(AnimChan *c, int dt);
int abs(int x);
int func_80032A14(CobjetMotoHumain *b);
int MotoWobble(CobjetMotoHumain *b);
void MotoTurn(CobjetMotoHumain *b);
void VecTurnSide(Vector3 *v, int shift, int a, int b);
void VecScaleToLength(Vector3 *v, int len, int shift);
void MotoTyreWear(CobjetMotoHumain *b);
void MotoPlaceAt(CobjetMotoHumain *b, Vector3 *p, SVECTOR *r);
int MotoShouldShiftUp(CobjetMotoHumain *b);
void MotoPlaceFrom(CobjetMotoHumain *b, CobjetMotoHumain *s);
}

static inline void VecCopyL_16(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// The link copied member by member
static inline void LinkCopy(RacePos *d, RacePos *s) {
    d->m_next = s->m_next;
    d->m_prev = s->m_prev;
    d->m_lastPrev = s->m_lastPrev;
    d->m_ahead = s->m_ahead;
    d->m_behind = s->m_behind;
    VecCopyL_16(&d->m_n1, &s->m_n1);
    d->m_d1 = s->m_d1;
    d->m_s1 = s->m_s1;
    d->m_frac = s->m_frac;
    VecCopyL_16(&d->m_n2, &s->m_n2);
    d->m_d2 = s->m_d2;
    d->m_s2 = s->m_s2;
    d->m_sec1 = s->m_sec1;
    d->m_pt1 = s->m_pt1;
    d->m_sec2 = s->m_sec2;
    d->m_pt2 = s->m_pt2;
    d->m_lastDist = s->m_lastDist;
    d->m_dist = s->m_dist;
    d->m_58 = s->m_58;
    d->m_lane = s->m_lane;
    d->m_place = s->m_place;
    d->m_groupRank = s->m_groupRank;
    d->m_placed = s->m_placed;
}

// A byte field read signed (lb), as the original's
#define S8(f) (*(s8 *)&(f))
#define CLAMP16(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

/* Matched over groups 2o to D41c (docs/matching/issue-17-langimg-chunk16.md):
 * the motor read through b->m_motor at every use, its m_130 read again for
 * the blend's divisor (z2), u set in each arm's body (so PRE keeps the
 * join's own), &p50/&p70 in pointers before VecMulToK, the m_20 test in a
 * block local, and the spin arm's pointer through u behind OPAQUE. */

/* The bike's velocity blended toward its heading and slowed, then the
 * values at 0x39C, m_yawStep, m_yaw and 0xCC set from the speed, the slide
 * and the motor's tables. */
void VecNegToV(Vector3 *d, Vector3 *s) __asm__("VecNegTo");
void func_80022D20_void(Vector3 *out, Vector3 *in) __asm__("VecPerpY_12c");
/* The turn (MotoSteer): m_turnDir turned by the steering's force (the
 * motor's m_124/m_126 by the speed, less in the air or on one wheel, and
 * the wobble's), the velocity's direction moved towards it by the grip
 * (less with worn tyres, m_tyreGrip), and from that m_yawStep, the lean,
 * the slide across the heading (a crash when it's too big at speed),
 * m_yaw and m_CC. An impact's spin (m_spin) keeps the turn its way. */
void MotoTurn(CobjetMotoHumain *b) {
    int t = b->m_speed / (b->m_topSpeed / 4096);
    int r = t < 0 ? 0 : (t > 0x1000 ? 0x1000 : t);
    int snd;
    Vector3 h, d, w, v, p50, p60, p70, p80, p90;
    int dot, q, lim, sc, f, force, e, a, c, ok;
    Vector3 *u;

    t = r;
    snd = func_80032A14(b);
    h = b->m_330;
    d = h;
    VecShr(&d, 14);
    dot = VecDotShift(&b->m_velocity, &d, 17);
    w = b->m_velocity;
    b->m_488 = 0;
    if (dot < 0x20000) {
        int g;

        dot >>= 5;
        g = CLAMP16(dot, 0, 0x1000);
        VecMulFix(&w, g);
    }
    if (b->m_58 == 1) {
        b->m_488 = 0x1000;
    } else if (b->m_throttleHeld) {
        if (b->m_58 != 0 && S8(b->m_4D8)) {
            b->m_488 = dot / 2;
        } else {
            b->m_488 = 0;
        }
    } else {
        b->m_488 = 0x1000 - dot * 2;
    }
    b->m_488 = CLAMP16(b->m_488, 0, 0x1000);
    VecShrTo(&v, &h, 8);
    VecAdd(&w, &v);
    w.vy = 0;
    VecSetLength64(&w, 26);

    {
        int p = b->m_motor->m_124;

        if (b->m_58 == 1 && b->m_4D9) {
            p = p * 3 / 2;
        }
        q = b->m_motor->m_126 + (p - b->m_motor->m_126) * t / 4096;
    }
    if ((b->m_motor->m_20 & 1) && b->m_48C != 0 && b->m_48C != 3) {
        q = q * 0x4CC / 4096;
    } else {
        if (b->m_state->m_onGround == 0) {
            b->m_484 += b->m_frameMs;
            if (b->m_58 == 3) {
                q = q * 0x1666 / 4096;
            } else {
                q = q * 0x385 / 4096;
            }
        } else if (b->m_state->m_frontDown != b->m_state->m_backDown) {
            b->m_484 += b->m_frameMs;
            if (b->m_484 > 300) {
                q = q * 0x4CC / 4096;
            }
        } else {
            b->m_484 = 0;
        }
    }
    sc = 0x1000;
    if (b->m_speed < 0x4000) {
        sc = b->m_speed / 4;
    }
    f = q * b->m_frameMs / 1000;
    e = MotoWobble(b);
    a = 0;
    if (S8(b->m_2E3)) {
        a = 0x1000 - (b->m_2EC << 12) / 4000;
        if (b->m_state->m_00 & 4) {
            a = -a;
        }
        a = MULSHIFT(a, b->m_motor->m_120, 12);
    }
    c = 0;
    if (S8(b->m_416) && b->m_58 == 2) {
        c = MULSHIFT(b->m_424 * 0xB33 / 4096, b->m_motor->m_120, 12);
    }
    force = (b->m_steer + e + a + c) * f;
    if (sc != 0x1000) {
        force = MULSHIFT(force, sc, 12);
    }

    if (S8(b->m_4DA)) {
        if (b->m_speed >= 0x1000) {
            Vector3 *q, *s; // &p50 and &p70 in registers before the calls, as the original's

            v = b->m_velocity;
            VecScaleToLength(&v, 0x4000000, 17);
            if (b->m_518 == 0) {
                b->m_steer = -b->m_steer;
                func_80022D20_void(&p50, &b->m_velocity);
                if (VecDotShift(&p50, &h, 26) > 0) {
                    VecNegToV(&p60, &p50);
                    VecCopyL_16(&p50, &p60);
                }
                VecSetLength64(&p50, 26);
                VecCopyL_16(&b->m_51C, &p50);
            }
            u = &b->m_turnDir;
            q = &p50;
            s = &p70;
            VecMulToK(&p80, 10 - b->m_518, u);
            VecDivTo(s, &p80, 11 - b->m_518);
            VecDivTo(&p90, &b->m_51C, 11 - b->m_518);
            VecAddTo(q, s, &p90);
            VecCopyL_16(u, &p50);
            VecSetLength64(u, 26);
            b->m_518++;
            if (b->m_518 == 11) {
                b->m_54->m_187 = -4;
                b->m_4DA = 0;
                b->m_518 = 0;
            }
        } else {
            b->m_4DA = 0;
            b->m_518 = 0;
        }
    } else {
        if (b->m_spinTime > 0 && b->m_spin) {
            Vector3 *n;
            int k;

            // The original computes the pointer into u's $s5 and copies it to n's $s1. OPAQUE
            // keeps the two apart: without it CSE takes n for u (or combine folds the copy away)
            u = &b->m_turnDir;
            OPAQUE(u);
            n = u;
            v = h;
            p50.vx = v.vz;
            p50.vy = 0;
            p50.vz = -v.vx;
            k = VecDotShift(n, &p50, 26);
            if ((b->m_spin < 0 && k > 0) || (b->m_spin > 0 && k < 0)) {
                VecCopyL_16(&b->m_turnDir, &v);
                b->m_turnDir.vy = 0;
                VecSetLength64(&b->m_turnDir, 26);
            }
            if ((b->m_spin < 0 && b->m_steer > 0) || (b->m_spin > 0 && b->m_steer < 0)) {
                b->m_steer = 0;
            } else if (abs(force) >= 0x418A) {
                VecTurnSide(&b->m_turnDir, 26, force * 4, 26);
                b->m_turnDir.vy = 0;
                VecSetLength64(&b->m_turnDir, 26);
            }
        } else if (abs(force) >= 0x418A) {
            u = &b->m_turnDir;
            VecTurnSide(u, 26, force * 4, 26);
            b->m_turnDir.vy = 0;
            VecSetLength64(u, 26);
        }
    }

    u = &b->m_turnDir;
    {
        int fl = b->m_motor->m_20 & 8; // a local, so its load gets $v0 first

        ok = !fl;
    }
    if (b->m_58 == 1) {
        ok = 0;
    }
    if (ok && b->m_state->m_onGround) {
        int k = VecDotShift(&w, u, 26) >> 14;
        int g;

        k = CLAMP16(k, -0x1000, 0x1000);
        g = (0x1000 - k) / 2;
        if (b->m_motor->m_16C && b->m_58 == 2) {
            int n = b->m_motor->m_config.m_setups[b->m_motor->m_setup].m_tyres;

            if (n == 1) {
                g = g * 0x1333 / 4096;
            } else if (n == 0) {
                g = g * 0x1666 / 4096;
            }
            g = CLAMP16(g, 0, 0x1000);
        }
        if (b->m_58 == 1 && !b->m_4D9) {
            g *= 3;
            g = CLAMP16(g, 0, 0x266);
        }
        if (b->m_58 == 0 && b->m_speed < 0xA000) {
            g = g * b->m_speed / 40960;
        }
        lim = 0x1000 - g * 2;
        lim = (lim >> 1) + 0x800;
        if (b->m_58 == 0) {
            if (lim < 0x999) {
                lim = 0x999;
            }
        } else if (lim < 0x333) {
            lim = 0x333;
        }
        if (b->m_58 == 1) {
            if (b->m_4D9) {
                int o = b->m_470;
                int dd = (0x1000 - o) / 32;

                if (dd < 32) {
                    dd = 32;
                }
                b->m_470 = o + dd;
                b->m_470 = CLAMP16(b->m_470, 0, 0x1000);
                if (b->m_470 < lim) {
                    b->m_470 = lim;
                }
            } else {
                int o = b->m_470;

                if (o < lim) {
                    int dd = (lim - o) / 64;

                    if (dd < 8) {
                        dd = 8;
                    }
                    b->m_470 = o + dd;
                    b->m_470 = CLAMP16(b->m_470, 0, lim);
                } else {
                    b->m_470 = lim;
                }
            }
        } else {
            b->m_470 = lim;
        }
    } else {
        int o = b->m_470;

        if (o != 0x1000) {
            if (b->m_state->m_onGround == 0 && b->m_58 == 1) {
                int dd = (0x1000 - o) / 16;

                if (dd < 64) {
                    dd = 64;
                }
                if (o + dd > 0x1000) {
                    dd = 0x1000 - o;
                }
                VecMulFix(&b->m_velocity, 0x1000 - dd);
                MotoUpdateSpeed(b);
                b->m_470 += dd;
            } else {
                VecMulFix(&b->m_velocity, b->m_470);
                MotoUpdateSpeed(b);
                b->m_470 = 0x1000;
            }
        }
    }

    v = w;
    {
        int z = b->m_motor->m_130;

        if (z <= 0) {
            sc = r * 2;
            sc = CLAMP16(sc, b->m_motor->m_128, b->m_motor->m_12C);
            if (b->m_tyreGrip) {
                sc += -b->m_tyreGrip * 61 / 4096;
                sc = CLAMP16(sc, 0, 0xFD7);
            }
        } else {
            int hi = b->m_motor->m_12C;
            int k = b->m_motor->m_132;
            int lo = b->m_motor->m_128;
            int z2 = b->m_motor->m_130;

            if (b->m_tyreGrip) {
                hi += -b->m_tyreGrip * 61 / 4096;
                hi = CLAMP16(hi, 0, 0xFD7);
            }
            if (r < z) {
                sc = lo + (hi - lo) * k / 4096 * t / z2;
            } else if (k < 0x1000) {
                sc = hi - (hi - (lo + k * (hi - lo) / 4096)) * (0x1000 - r) / (0x1000 - z);
            } else {
                sc = hi;
            }
        }
    }
    if (b->m_454) {
        sc = b->m_motor->m_134;
    }
    VecMulFix(&w, sc);
    p50 = b->m_turnDir;
    VecMulFix(&p50, 0x1000 - sc);
    VecAdd(&w, &p50);
    if (b->m_state->m_onGround) {
        int k;

        p60.vx = v.vz;
        p60.vy = 0;
        p60.vz = -v.vx;
        k = VecDotShift(&p60, &w, 26) >> 10;
        k = CLAMP16(k, -0x3333, 0x3333);
        if (b->m_motor->m_138) {
            k = MULSHIFT(k, 0x1000 - b->m_motor->m_138, 12);
        }
        b->m_yawStep += k;
        if (b->m_58 == 1 && !b->m_4D9) {
            int x = MULSHIFT(k, b->m_speed, 16) * 1000 / b->m_frameMs;

            if (abs(x) > b->m_motor->m_4C) {
                b->m_4D9 = 1;
            }
        }
    }
    {
        int k, rr, z, y;

        p60.vx = b->m_turnDir.vz;
        p60.vy = 0;
        p60.vz = -b->m_turnDir.vx;
        k = VecDotShift(&w, &p60, 26) >> 14;
        rr = r;
        rr = CLAMP16(rr, 0x333, 0xF33);
        z = b->m_motor->m_144 * (0x1000 - rr) / 4096 + 0x1000;
        k = MULSHIFT(k, z, 12);
        k = CLAMP16(k, -0x1000, 0x1000);
        if (b->m_58 == 0 && snd) {
            k = MULSHIFT(k, 0x1000 - snd / 2, 12);
        }
        if (b->m_spinTime) {
            k = k * (0x1000 - (b->m_spinTime << 12) / 1000) / 4096;
        }
        y = -k * b->m_motor->m_110 / 4096;
        if (b->m_spinTime) {
            y = (b->m_lean + y) / 2;
        }
        if (b->m_58 == 1 && b->m_speed < 0x10000) {
            y = (b->m_lean + y) / 2;
        }
        if (S8(b->m_4DA)) {
            y = b->m_lean - b->m_lean / (11 - b->m_518);
        }
        if (b->m_58 == 0 && b->m_speed < 0xA000) {
            y = y * b->m_speed / 40960;
        }
        y = CLAMP16(y, -b->m_motor->m_110, b->m_motor->m_110);
        if (b->m_motor->m_20 & 1) {
            func_8006BBC4(&b->m_49C, b->m_frameMs);
            b->m_lean = y;
            if (b->m_49C.m_00) {
                b->m_lean = y + b->m_49C.m_00 * b->m_498 / 4096;
            }
        } else {
            b->m_lean = y;
        }
    }
    {
        int dl, d2, o;

        p70.vx = h.vz;
        p70.vy = 0;
        p70.vz = -h.vx;
        VecShr(&p70, 14);
        dl = VecDotShift(&w, &p70, 26);
        b->m_slide = dl;
        if (b->m_58 == 0 && !S8(b->m_4DA) && b->m_speed > 0xA000 && abs(dl) >= 0x99A) {
            b->m_54->m_187 = -4;
        }
        if (b->m_motor->m_20 & 1) {
            b->m_F8 = b->m_49C.m_00 * b->m_498 / 4096;
        } else {
            b->m_F8 = 0;
        }
        d2 = VecDotShift(u, &p70, 26);
        dl = MULSHIFT(0x1000 - snd, dl, 12) + MULSHIFT(snd, d2, 12);
        if (b->m_spinTime) {
            dl = dl * (0x1000 - (b->m_spinTime << 12) / 1000) / 4096;
        }
        if ((b->m_motor->m_20 & 1) && b->m_48C != 0 && b->m_48C != 3) {
            dl = CLAMP16(dl, -0x80, 0x80);
        }
        dl <<= 4;
        b->m_yaw += dl;
        o = (b->m_steer << 12) / b->m_motor->m_120;
        o = CLAMP16(o, -0x1000, 0x1000);
        {
            int z = 0x1000 - b->m_speed / 30;

            if (z < 0) {
                z = 0;
            }
            o = o * z / 4096;
        }
        if (abs(b->m_slide) > 16) {
            int n = b->m_slide * 3 / 4;

            if (b->m_58 == 0) {
                n *= 2;
            }
            if (b->m_58 == 2) {
                n *= 4;
            } else if (b->m_58 == 1) {
                n *= 2;
            }
            o += n;
            o = CLAMP16(o, -0x1000, 0x1000);
        }
        b->m_CC = (b->m_CC + b->m_motor->m_100 * o / 4096) / 2;
    }
}

/* The clamps are nested ?:s (the power into its own variable, the low end
 * of hi through hi, the motor's bound compared as hi > bound), the three
 * flag bytes read through S8() and the targets stored in each arm (one
 * store after cross-jumping). Every arm reads the motor through b->m_motor
 * each time, with no local: GCSE's PRE then keeps the copies the original
 * makes in the m_16C tests' delay slots, and in arm 1 the copy reads 0x13C
 * and the load 0x120, as the original. The ratio is copied back into s
 * (s = r;) for the arm 1 term, which gives the original's registers at the
 * top. b is a const pointer: its stack home is then unchanging, so
 * local-alloc gives the low gear's 0x266 a second REG_EQUIV (the m_08 it is
 * stored to), and that keeps jump2's "x = a; goto l" rewrite off it
 * (docs/matching_techniques.md, "A const pointer parameter"). */
/* The engine sound channel's range from the speed and the motor, its
 * target set by the bike's state; the wheelie and slide flags at 0x4D8 and
 * 0x4D9, the flag 0x4DA when one ends. */
int func_80032A14(CobjetMotoHumain *const b) {
    int s = b->m_speed / (b->m_topSpeed / 4096);
    int r = s < 0 ? 0 : (s > 0x1000 ? 0x1000 : s);
    int lo, hi, f;

    s = r;
    do {
        lo = 0;
    } while (0);
    hi = 0x1000;
    if (b->m_58 == 2) {

        lo = b->m_motor->m_13A;
        if (b->m_motor->m_16C) {
            int k = b->m_motor->m_config.m_setups[b->m_motor->m_setup].m_tyres;

            if (k == 1) {
                lo += 0x199;
            } else if (k == 2) {
                lo += 0x333;
            }
        }
        hi = b->m_motor->m_13C;
    } else if (b->m_58 == 1) {
        lo = b->m_motor->m_13A;
        if (b->m_motor->m_16C) {
            int k = b->m_motor->m_config.m_setups[b->m_motor->m_setup].m_tyres;

            if (k == 1) {
                lo += 0xA3;
            } else if (k == 2) {
                lo += 0x147;
            }
        }
        if (!b->m_4D9) {
            int d = (b->m_motor->m_13C - lo) * s / 4096;
            int q = (b->m_steer << 12) / b->m_motor->m_120;

            int c = q < -0x1000 ? -0x1000 : (q > 0x1000 ? 0x1000 : q);

            d = d * abs(c) / 4096;
            lo += d;
        }
        hi = b->m_motor->m_13C;
    } else if (b->m_58 == 0) {

        if (b->m_motor->m_20 & 1) {
            int tgt = 0;
            int st = (s8)b->m_48C;

            if (st == 3) {
                tgt = 0x4CC;
            } else if (st) {
                tgt = 0xCCC;
            }
            b->m_494 += (tgt - b->m_494) / 4;
            if (tgt < b->m_494) {
                b->m_494 -= 2;
                if (b->m_494 < tgt) {
                    b->m_494 = tgt;
                }
            } else if (b->m_494 < tgt) {
                b->m_494 += 2;
                if (tgt < b->m_494) {
                    b->m_494 = tgt;
                }
            }
            hi = b->m_494;
            lo = hi;
        } else {
            if ((b->m_offRoad & 2) || (b->m_offRoad & 1)) {
                hi = r;
                hi = hi < 0x800 ? 0x800 : (hi > b->m_motor->m_13C ? b->m_motor->m_13C : hi);
            } else if (gRace->m_race->m_10->m_state == 7 && b->m_spinTime > 0 && b->m_spin) {
                hi = r;
                hi = hi < 0x800 ? 0x800 : (hi > b->m_motor->m_13C ? b->m_motor->m_13C : hi);
            }
            lo = b->m_motor->m_13A;
        }
    }
    if ((b->m_motor->m_20 & 4) && r > 0x1000) {
        b->m_47C -= b->m_frameMs;
        if (b->m_47C <= 0) {
            b->m_47C = (b->m_pos.vx + b->m_pos.vz) % 1000;
            if (!b->m_478 && (b->m_pos.vy & 1)) {
                b->m_478 = 1;
            } else {
                b->m_478 = 0;
            }
        }
    } else {
        b->m_478 = 0;
    }
    if (b->m_58 == 1) {
        if (b->m_braking) {
            b->m_4D9 = 1;
        } else if (b->m_4D9) {
            Vector3 w;

            w.vy = 0;
            w.vx = b->m_velocity.vz;
            w.vz = -b->m_velocity.vx;
            VecSetLength64(&w, 17);
            if (abs(VecDotShift(&b->m_330, &w, 17) >> 14) < 0x100) {
                b->m_4D9 = 0;
            }
        }
    } else if (b->m_topSpeed / 2 < b->m_speed && b->m_braking && abs(b->m_lean) >= 0xCCD) {
        if (!b->m_lastBraking) {
            b->m_4D9 = 1;
        }
    } else if (!b->m_braking) {
        if (b->m_4D9 && b->m_topSpeed / 3 < b->m_speed) {
            b->m_4DA = 1;
        }
        b->m_4D9 = 0;
    }
    if (b->m_58 == 0) {
        if (b->m_topSpeed / 3 < b->m_speed && b->m_boost && abs(b->m_lean) >= 0x99A) {
            if (!b->m_lastBoost) {
                b->m_4D8 = 1;
                b->m_4D4 = 0;
            }
        } else if (!b->m_boost) {
            if (S8(b->m_4D8)) {
                b->m_4DA = 1;
            }
            b->m_4D8 = 0;
        }
        if (S8(b->m_4D8)) {
            b->m_4D4 += b->m_frameMs;
            if (b->m_4D4 >= 0x1C3) {
                b->m_4D8 = 0;
                b->m_4DA = 1;
            }
        }
    } else if (b->m_58 != 1) {

        if (b->m_state->m_onGround) {
            if (b->m_speed > 0x400 && b->m_boost && abs(b->m_lean) >= 0x334) {
                b->m_4D8 = 1;
            } else if (!(b->m_state->m_00 & 0x80) || !b->m_throttleHeld) {
                if (S8(b->m_4D8)) {
                    b->m_4D8 = 0;
                }
            }
        } else {
            b->m_4D8 = 0;
        }
    }
    f = 0;
    if ((b->m_offRoad & 2) || (b->m_offRoad & 1)) {
        if (b->m_480 >= 0x97) {
            f = 1;
        }
        b->m_480 += b->m_frameMs;
    } else {
        b->m_480 = 0;
    }
    if (gRace->m_race->m_10->m_state == 7 && b->m_spinTime > 0 && b->m_spin) {
        f = 1;
    }
    if (b->m_478 || (*(u32 *)&b->m_4D8 & 0xFFFFFF) || S8(b->m_2E3)) {
        f = 1;
    }
    b->m_454 = 0;
    if (f) {
        b->m_454 = 1;
        b->m_4B8.m_04 = hi;
        if (b->m_58 == 0) {
            if (*(u16 *)&b->m_4D8) {
                b->m_4B8.m_08 = 0x333;
            } else {
                b->m_4B8.m_08 = 0x666;
            }
        } else if (b->m_58 == 1) {
            if (b->m_4D9) {
                b->m_4B8.m_08 = 0x4CC;
            } else {
                b->m_4B8.m_08 = 0x333;
            }
        } else if (b->m_58 == 2) {
            b->m_4B8.m_08 = 0x333;
        } else {
            b->m_4B8.m_08 = 0x400;
        }
    } else {
        b->m_4B8.m_04 = lo;
        if (b->m_58 == 0) {
            b->m_4B8.m_08 = 0x266;
        } else if (b->m_58 == 2) {
            b->m_4B8.m_08 = 0x51E;
        } else if (b->m_58 == 1) {
            b->m_4B8.m_08 = 0x2E1;
        } else {
            b->m_4B8.m_08 = 0x400;
        }
    }
    if (b->m_4B8.m_04 < lo) {
        b->m_4B8.m_04 = lo;
    }
    if (hi < b->m_4B8.m_04) {
        b->m_4B8.m_04 = hi;
    }
    b->m_4B8.m_0C = 0x800;
    func_8006BBC4(&b->m_4B8, b->m_frameMs);
    return b->m_4B8.m_00;
}

/* The tyres' grip by the time ridden (above 3 m/s, with the motor's m_16C,
 * the first motor kind): tyres 0 from 1 down to -1 between 60 and 120
 * s, tyres 2 from -1 up to 1 over 120 s, tyres 1 nothing. */
void MotoTyreWear(CobjetMotoHumain *b) {
    if (!b->m_58 && b->m_motor->m_16C && b->m_speed > 0x3000) {
        int t = b->m_tyreTime += b->m_frameMs;
        int k = b->m_motor->m_config.m_setups[b->m_motor->m_setup].m_tyres;

        if (k == 0) {
            if (t <= 59999) {
                b->m_tyreGrip = 0x1000;
            } else if (t <= 119999) {
                b->m_tyreGrip = 0x1000 - ((t / 60 - 1000) << 13) / 1000;
            } else {
                b->m_tyreGrip = -0x1000;
            }
        } else if (k == 2) {
            if (t > 119999) {
                b->m_tyreGrip = 0x1000;
            } else {
                b->m_tyreGrip = ((t / 60) << 12) / 1000 - 0x1000;
            }
        } else {
            b->m_tyreGrip = 0;
        }
    }
}

void MotoPlaceAt(CobjetMotoHumain *b, Vector3 *p, SVECTOR *r) {
    u16 e;

    VecCopyL_16(&b->m_pos, p);
    *(SVECTOR *)&b->m_rx = *r;
    MotoPlace(b);
    MotoUpdateSpeed(b);
    e = b->m_motor->m_idle;
    b->m_gear = 0;
    b->m_clutch = 2;
    b->m_3F4 = 1;
    b->m_61 = 1;
    b->m_110 = 0;
    b->m_accel = 0;
    b->m_2BC = e;
    func_800630D8(b);
    b->m_40C = 1;
    b->m_drive = 0;
    b->m_torqueBoost = 0x1000;
}

// Past this gear's upshift speed: the dashboard's shift light (chunk_57)
int MotoShouldShiftUp(CobjetMotoHumain *b) {
    if (b->m_58 == 3) {
        return 0;
    }
    return b->m_speed > b->m_motor->m_upshift[b->m_gear];
}

// The bike put where s is (its position, angles and place on the track), for
// a bike replacing another (chunk_32)
void MotoPlaceFrom(CobjetMotoHumain *b, CobjetMotoHumain *s) {
    SVECTOR r, a;

    VecCopyL_16(&b->m_pos, &s->m_pos);
    MatAngles(s->m_34, &a);
    r = a;
    *(SVECTOR *)&b->m_rx = r;
    LinkCopy(&b->m_1B4, &s->m_1B4);
    MotoPlace(b);
    VecCopyL_16(&b->m_lastPos, &s->m_lastPos);
    VecShl(&b->m_lastPos, 5);
    VecCopyL_16(&b->m_lastState->m_pos, &b->m_lastPos);
    func_80063848(b, s);
    b->m_61 = 1;
}

/* chunk_17's head, to MatRotationSV_17, this file's deferred inline (docs/source_files.md) */

// Codegen: CrashBodyStart matches only with this declared void (its result
// unused; vecmath.h's returns m)

/* The bike's object updated from its physics (bike.h), the cockpit view (cockpit.h), the
 * track's visibility sections (trackvis.h) and the crash's body set up on chunk_18's shapes
 * (docs/matching/issue-18-langimg-chunk17.md). */

extern "C" {
/* The overheat light's frames (cockpit.h), the file's data (0x800C4D78) */

// Two words copied together

// Eight words copied together

// A pointer to member's three parts

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_17(void *a, SVECTOR *v);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
int func_80063A30(CobjetMotoHumain *b);
// cobjet.h's D_800CBCA0 (an int there) as the sprite it is here
// The clut, read as an array: its high half then has a register of its own (lui $v0, lw $a2)
}

static inline void VecCopyL17(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// A racer's bike, the cockpit's
static inline CobjetMotoHumain *CockpitBike(RaceEntry *e) {
    return (CobjetMotoHumain *)e->m_bike;
}

extern "C" {
void MotoShouldShiftUp_17(CobjetMotoHumain *b) asm("MotoShouldShiftUp");
void func_800631A4(CobjetMotoHumain *b);
void func_80063398(CobjetMotoHumain *b);
int MotoForwardSpeed_17(CobjetMotoHumain *b, void *m) asm("MotoForwardSpeed");
int func_800B6318(void);
}

static inline void SetT17(MATRIX *m, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void SetSV17(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// 2 pi is subtracted as sp * 2 in the first loop's body: the loop's own block doesn't know
// sp, so the product is hoisted, then folded to 0x6486 in a register (subu), and the angle
// is reloaded at the loop's top. The factor's three products are written out, reading
// b->m_470 in each (an inline taking it as k swapped the copy's registers).
// The bike's state for the frame: its position and speeds from the frame's motion, its
// gear and engine speed, its angles wrapped to +-pi, and its model's matrix.
void MotoUpdateObject(CobjetMotoHumain *b) {
    Vector3 *pos;
    int i;
    int n;
    int s;
    int pi;
    int sp;
    SVECTOR r;
    SVECTOR *rp;

    MotoShouldShiftUp_17(b);
    pos = &b->m_pos;
    VecCopyL17(&b->m_lastPos, pos);
    func_800631A4(b);
    b->m_sinceCrash += b->m_frameMs;
    VecCopyL17(pos, &b->m_state->m_pos);
    VecShr(pos, 5);
    VecCopyL17(&b->m_11C, &b->m_velocity);
    VecShr(&b->m_11C, 5);
    VecCopyL17(&b->m_9C, &b->m_rearWheel);
    VecShr(&b->m_9C, 5);
    VecCopyL17(&b->m_B4, &b->m_frontWheel);
    VecShr(&b->m_B4, 5);
    if (!b->m_54->m_187) {
        b->m_10C = b->m_speed;
        b->m_110 = MotoForwardSpeed_17(b, 0);
        if (b->m_470 != 0x1000) {
            b->m_10C = MULSHIFT(b->m_10C, b->m_470, 12);
            b->m_110 = MULSHIFT(b->m_110, b->m_470, 12);
            b->m_E4 = MULSHIFT(b->m_E4, b->m_470, 12);
        }
    }
    {
        int f = b->m_state->m_frontDown != 0;

        if (b->m_state->m_backDown) {
            f |= 2;
        }
        b->m_158 = f;
    }
    if (!b->m_58) {
        VecCopyL17(&b->m_138, &b->m_330);
    } else {
        VecCopyL17(&b->m_138, &b->m_33C);
    }
    VecShr(&b->m_138, 14);
    if (b->m_58 == 3) {
        b->m_12C = 2;
    } else {
        b->m_12C = b->m_gear + 1;
        if (b->m_automatic && !b->m_clutchIn) {
            b->m_12C = 0;
        }
    }
    {
        Motor *m = b->m_motor;
        int x = b->m_2BC;
        int cur = b->m_12E;
        int lo = m->m_idle;

        s = cur + ((x - lo) << 12) / (cur + (0x1000 - lo));
        if (s == cur) {
            s += func_800B6318() * 122 >> 15;
        }
    }
    b->m_132 = s;
    b->m_130 = (b->m_130 + s) / 2;
    if (b->m_58 != 1 && b->m_158 == 3) {
        b->m_134 = b->m_110;
    } else {
        b->m_134 = b->m_10C;
    }
    if (b->m_motor->m_112) {
        b->m_134 = b->m_134 * (b->m_motor->m_112 + 1) / (b->m_topSpeed * 36 / 40960);
    }
    b->m_D0 = b->m_3FC;
    b->m_108 = 1;
    b->m_rz = ((b->m_lean + b->m_444) << 12) / 25736;
    b->m_rx = (b->m_pitch << 12) / 25736;
    b->m_128 = ((b->m_frontWheel.vy - b->m_3C4.vy) >> 5) * 1000 / b->m_frameMs;
    i = 0;
    pi = 0x3243F;
    if (b->m_yaw > pi) {
        int t = pi * 2;

        while (b->m_yaw > pi && i < 100) {
            b->m_yaw -= t;
            i++;
        }
    }
    if (b->m_yaw < -pi) {
        int t = pi * 2;

        while (b->m_yaw < -pi && i < 200) {
            b->m_yaw += t;
            i++;
        }
    }
    b->m_ry = (((b->m_yaw >> 4) + b->m_F8) << 12) / 25736;
    n = 0;
    sp = 0x3243;
    if (b->m_ry > sp) {
        while (b->m_ry > sp && n < 100) {
            b->m_ry -= sp * 2;
            n++;
        }
    }
    if (b->m_ry < -sp) {
        int t = sp * 2;

        while (b->m_ry < -sp && n < 200) {
            b->m_ry += t;
            n++;
        }
    }
    rp = &r;
    SetSV17(rp, b->m_rx, b->m_ry, -b->m_rz);
    MatRotationV(&b->m_mat, rp);
    *b->m_34 = b->m_mat;
    SetT17(b->m_34, &b->m_pos);
    func_80063398(b);
}

void MatRotationSV_17(void *a, SVECTOR *v) {
    MatRotation(a, v->vx, v->vy, v->vz);
}
