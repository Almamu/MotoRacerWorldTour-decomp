#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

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
void MotoImpactSpin(CobjetMotoHumain *b, int a, int c);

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
static inline void SetTrans(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

#ifdef NON_MATCHING
/* Group D86 (107 to 15 aligned, 432 built as the original): each spring's
 * inner MULSHIFT writes its result back into the product it shifts
 * (MULSHIFT_TO15 below, p in and out). With one pseudo for an input and
 * the early-clobber output, both get the same register and reload moves
 * the output through a spill register and copies it back, the original's
 * `or $s0` / `addu $v0, $s0, $zero`; that is also why it saves $s1 (a
 * second spill register, for the shift). The plain `p = MULSHIFT(p, w,
 * 13)` doesn't: r_ is a pseudo of its own, which local alloc keeps off the
 * product's register (with p block-local; 160). Each x as `x = ...; x >>=
 * 5;` and the front force as `f = ...; f <<= 12;` (the shift into f's
 * register, as the original's), 42; then tools/sweep.py greedy: the clamp
 * of d in a do { } while (0), the front spring's kd read after x, and the
 * back spring's setup read through b->m_motor (m, PRE's copy and t then
 * take the original's $t2, $t5 and $t3). Left: d in $v1 where the original
 * has it in $a2 (split into `d = ... >> 5; d = (d << 12) / ...` it is the
 * same), and the back spring's `f += ka` scheduled before the damping's
 * loads (moved after the product or the inner MULSHIFT: 15, 80). The
 * clamps as `x < -X ? -X : x > X ? X : x` from group 2o. */
// MULSHIFT with its result written into d (the same instructions, the
// same constraints): MULSHIFT_TO15(p, p, ...) gives the output its input's
// pseudo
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
    int c, d, g, w, t, k, f, x;
    int ka, kd;

    d = (((b->m_frontWheel.vy - b->m_rearWheel.vy) >> 5) << 12) / m->m_14C;
    do {
        c = d < -0xC00 ? -0xC00 : d > 0xC00 ? 0xC00 : d;
    } while (0);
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
            f += ka;
            int p = -kd * (b->m_nextState->m_backTravel - b->m_state->m_backTravel);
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
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_15", MotoSuspensionPitch);
#endif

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
            VecCopyL(&b->m_nextState->m_pos, &f);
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

/* A bike hitting another (chunk_40's two bikes' models): its velocity
 * set to p, its position this frame redone from it, an impact's spin
 * started; m_5B and m_5D the impact and the speed it lost (0-255, the
 * pad's vibration); with f, its entry's m_187 set (it crashes). */
void MotoSetHitVelocity(CobjetMotoHumain *b, Vector3 *p, int f) {
    int old = Speed15(b);
    Vector3 u, v;
    int d;

    VecCopyL(&b->m_velocity, p);
    VecShl(&b->m_velocity, 5);
    MotoUpdateSpeed(b);
    VecMulTo(&v, p, b->m_dt);
    VecDivTo(&u, &v, 0x1000);
    VecShl(&u, 5);
    VecAddToV(&v, &b->m_lastState->m_pos, &u);
    VecCopyL(&b->m_state->m_pos, &v);
    VecCopyL(&b->m_pos, &b->m_state->m_pos);
    VecShr(&b->m_pos, 5);
    SetTrans(b->m_34, &b->m_pos);
    MotoImpactSpin(b, 0, 1);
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
    VecCopyL(&b->m_turnDir, &b->m_330);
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
