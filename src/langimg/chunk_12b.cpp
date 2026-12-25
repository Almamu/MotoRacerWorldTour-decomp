#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

/* chunk_12's MotoGroundDrag, built with -fno-gcse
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
        if (abs(MotoForwardSpeed(b, 0)) > 0xF000) {
            f += MULSHIFT(0x36B0, abs(MotoForwardSpeed(b, 0)), 12) / (b->m_topSpeed / 4096);
        }
    } else if (b->m_offRoad & 2) {
        if (b->m_58 == 2) {
            if (abs(MotoForwardSpeed(b, 0)) > 0x7000) {
                f += MULSHIFT(0xFA0, abs(MotoForwardSpeed(b, 0)), 12) / (b->m_topSpeed / 4096);
            }
        } else if (abs(MotoForwardSpeed(b, 0)) > 0xF000) {
            f += MULSHIFT(0x1F40, abs(MotoForwardSpeed(b, 0)), 12) / (b->m_topSpeed / 4096);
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
            x = MotoForwardSpeed(b, 0);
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
            if (!(mo->m_20 & 1)) {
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
        still: {
            Motor *m2 = b->m_motor;

            b->m_29A = 0;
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
