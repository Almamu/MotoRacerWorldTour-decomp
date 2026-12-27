#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/cobjet.h"

/* The game's code built with GCC 2.91.66
 * (docs/matching/issue-10-langimg-chunk09.md). */

extern "C" {
int ratan2(long y, long x);
void MotoMatrixFromAngles(CobjetMotoHumain *b);
void MotoFrameStart(CobjetMotoHumain *b);
void MotoUpdateAngles(CobjetMotoHumain *b);
void VecTurnLimited(Vector3 *v, int shift, int a, int as, int b, int bs, int c, int cs);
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
void MatRotationSV_17(MATRIX *m, SVECTOR *rot);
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
    MatRotationSV_17(m, r);
    m->t[0] = m->t[1] = m->t[2] = 0;
}

// A turn about x by ang into m (its translation cleared)
static inline void RotX09(MATRIX *m, SVECTOR *r, int ang) {
    r->vy = 0;
    r->vz = 0;
    r->vx = ang;
    MatRotationSV_17(m, r);
    m->t[0] = m->t[1] = m->t[2] = 0;
}

// A turn about z by ang into m (its translation cleared)
static inline void RotZ09(MATRIX *m, SVECTOR *r, int ang) {
    r->vx = 0;
    r->vy = 0;
    r->vz = ang;
    MatRotationSV_17(m, r);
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
int MotoForwardSpeed(CobjetMotoHumain *b, int a);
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
    if (MotoForwardSpeed(b, 0) < 0) {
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
    b->m_E4 = MotoForwardSpeed(b, 0);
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
    e = MotoEngineSpeedAt(b, MotoForwardSpeed(b, 0));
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
    int v = MotoForwardSpeed(b, 0);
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

            if (MotorSpeedToRpm(b->m_motor, MotoForwardSpeed(b, 0), g) >= 0x1000) {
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
        int e = MotoForwardSpeed(b, 0);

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
