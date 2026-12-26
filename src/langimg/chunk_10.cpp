#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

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

static inline void VecCopy(Vector3 *d, Vector3 *s) {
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
        VecCopy(&b->m_moveDir, &v);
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
            VecCopy(&v, dir);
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

/* The bike crashes (chunk_39, when its entry's m_187 is set): its entry's
 * m_188 starts the fall (chunk_40), with v's angles if given. */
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

/* The bike put back on the track after a fall (chunk_40): placed, at the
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
    VecCopy(&b->m_rearWheel, &w);
    VecAddToV(&w, &p->m_pos, &v);
    VecCopy(&b->m_frontWheel, &w);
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
