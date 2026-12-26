#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"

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
void MotoPlaceWheels(CobjetMotoHumain *b, MotoState *m);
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
    MotoPlaceWheels(b, b->m_state);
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
