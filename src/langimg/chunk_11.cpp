#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-12-langimg-chunk11.md). */

extern "C" {
void MotoAirDrag(CobjetMotoHumain *b);
void MotoControlsStep(CobjetMotoHumain *b);
extern int gGameMode;
extern int D_800D5F30;
void MotoSimpleDrive(CobjetMotoHumain *b, int x, int y);
int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m);
int MotoWheelSpeedAt(CobjetMotoHumain *b, int x);
int MotoShiftUp(CobjetMotoHumain *b);
int MotoShiftDown(CobjetMotoHumain *b);
void MotoMatchEngineSpeed(CobjetMotoHumain *b);
void MotoGearbox(CobjetMotoHumain *b);
void PlaneY(Vector3 *v, Vector3 n);
void VecScaleToLength(Vector3 *v, int len, int shift);
void MotoSpeedTimers(CobjetMotoHumain *b);
extern int D_800C4D18[], D_800C4D24[]; // two 10-byte texts
void *memcpy(void *d, const void *s, unsigned int n);
extern char D_800C4D30[];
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
static inline void VecCopyL(Vector3 *d, Vector3 *s) {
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
        int v = MotoForwardSpeed(b, m);
        int top = b->m_topSpeed;
        int r;

        b->m_E4 = v;
        r = v < -top ? -top : v > top ? top : v;
        b->m_E4 = r;
        sp = r;
    } else {
        sp = MotoForwardSpeed(b, m);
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
    v = MotoForwardSpeed(b, 0) * 36 / 10;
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
                    memcpy(buf, D_800C4D18, 10);
                } else {
                    memcpy(buf, D_800C4D24, 10);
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
            int sp = MotoForwardSpeed(b, 0);
            int t = b->m_timer400m;

            b->m_speed400m = sp;
            b->m_done400m = 1;
            b->m_time400m = t;
            if ((u8)b->m_58 < 2 && gRace && !gRace->m_304) {
                sprintf((char *)&D_800D4798_la, D_800C4D30, t / 1000, t % 1000 / 10,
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
        int s = MotoForwardSpeed(b, 0);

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
                    VecCopyL(&w, &b->m_turnDir);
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
                    VecCopyL(&u, &z);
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

static inline void VecCopy(Vector3 *d, Vector3 *s) {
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
        VecCopy(&n, &b->m_rearNormal);
    } else if (b->m_state->m_frontDown) {
        VecCopy(&n, &b->m_frontNormal);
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
