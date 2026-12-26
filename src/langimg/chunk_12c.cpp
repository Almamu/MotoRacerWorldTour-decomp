#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* chunk_12 from func_8002A260 on, built without chunk_12b's -fno-gcse
 * (docs/matching/issue-13-langimg-chunk12.md). */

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
void MotoPlaceWheels(CobjetMotoHumain *b, MotoState *m);
void MotoSteer(CobjetMotoHumain *b);
void MotoResetSuspension(CobjetMotoHumain *b);
void MotoGroundForce(CobjetMotoHumain *b);
void MotoSteerAnalog(CobjetMotoHumain *b);
void MotoSteerDigital(CobjetMotoHumain *b);
void MotoTurn(CobjetMotoHumain *b);
// VecSubTo (a - b) as this file's original saw it: returning nothing.
// The definition (chunk_68) returns d; declared so, MotoMove's last
// copy gets its registers swapped.
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void VecPerpY(Vector3 *out,
              Vector3 *in); // returns out (chunk_08), declared void as this file saw it
void VecScaleToLength(Vector3 *v, int len, int shift);
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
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

            VecPerpY(&t, v);
            a = MULSHIFT(a, l, 20);
            w = *v;
            if (a) {
                VecScaleToLength(&t, a, 26);
                VecAdd(&w, &t);
                VecScaleToLength(&w, abs(l), 23);
            }
            VecCopyL(v, &w);
        }
    }
}

// The steering (RaceEntryStep): the stick's or the buttons' by the motor's
// flag 2, then the turn it makes
void MotoSteer(CobjetMotoHumain *b) {
    b->m_yawStep = 0;
    if (b->m_motor->m_20 & 2) {
        MotoSteerAnalog(b);
    } else {
        MotoSteerDigital(b);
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
        VecCopyL(&b->m_moveDir, &v);
        VecSetLength64(&b->m_moveDir, 20);
    } else {
        VecCopyL(&b->m_moveDir, &v);
        VecSetLength(&b->m_moveDir, 20);
    }
    VecShl(&b->m_moveDir, 6);
    VecCopyL(&b->m_step, &v);
    VecShr(&v, 3);
    VecAddToV(&w, &b->m_state->m_pos, &v);
    VecCopyL(&b->m_nextState->m_pos, &w);
    VecCopyL(&b->m_3C4, &b->m_3DC);
    VecCopyL(&b->m_3D0, &b->m_3E8);
    if (b->m_58) {
        w = b->m_330;
        VecShr(&w, 9);
        VecMulFix(&w, b->m_motor->m_14E);
        VecAddToV(&u, &b->m_nextState->m_pos, &w);
        VecCopyL(&b->m_frontWheel, &u);
        VecCopyL(&w, &b->m_330);
        VecShr(&w, 9);
        VecMulFix(&w, b->m_motor->m_14C);
        VecSubToV(&u, &b->m_frontWheel, &w);
        VecCopyL(&b->m_rearWheel, &u);
    } else {
        MotoPlaceWheels(b, b->m_nextState);
    }
    VecCopyL(&b->m_3DC, &b->m_frontWheel);
    VecCopyL(&b->m_3E8, &b->m_rearWheel);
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
            VecCopyL(&n, &t);
            n.vy = 0;
            VecSetLength(&n, 12);
        }
    } else {
        MotoState *m = b->m_state;

        if (m->m_frontDown) {
            if (m->m_backDown) {
                on = 1;
                VecCopyF(&n, &b->m_FC);
            } else {
                on = 1;
                VecCopyF(&n, &b->m_frontNormal);
            }
        } else if (m->m_backDown) {
            on = 1;
            VecCopyF(&n, &b->m_rearNormal);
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
            VecCopyL(&h, &w);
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
