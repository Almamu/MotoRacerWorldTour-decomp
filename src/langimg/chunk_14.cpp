#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/vtable.h"

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-15-langimg-chunk14.md). */

extern "C" {
void VecScaleToLength(Vector3 *v, int len, int shift);
void PlaneY(Vector3 *v, Vector3 n);
Vector3 *VecPerpY(Vector3 *out, Vector3 *in);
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

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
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

static inline void SVecZero(SVECTOR *v) {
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
                    VecCopyL(&n, &sum);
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
                SVecZero((SVECTOR *)&n);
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
                VecCopyL(&n, &s);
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
                VecCopyL(&n, p);
            } else {
                VecCopyL(&n, q);
            }
            if (MotoFollowGround1(b, v, n)) {
                MotoUpdateSpeed(b);
            }
        }
    }
    VecCopyL(&b->m_FC, &b->m_3B8);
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
        VecZero(&b->m_velocity);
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
            VecCopyL(&n, &b->m_rearNormal);
        } else if (m->m_frontDown) {
            VecCopyL(&n, &b->m_frontNormal);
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
    VecCopyL(&b->m_354, &b->m_330);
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
        VecCopyL(a, &h);
        VecPerpY(pw, a);
        VecNegTo(pu, pw);
        VecSetLength64(pu, 26);
        VecCrossShiftCall(pw, pu, a, 26);
        VecCopyL(c, &w);
        VecSetLength64(c, 26);
    } else {
        VecCopyL(a, &b->m_33C);
        VecCopyL(c, &b->m_348);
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

        VecZero(&a);
        VecZero(&c);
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
        VecCopyL(&pa, &a);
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
        VecCopyL(&pn, &n);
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
        VecCopyL(&b->m_velocity, &t);
    }
    MotoUpdateSpeed(b);
    VecSubTo(&a, v, &b->m_2AC);
    c = b->m_330;
    VecShr(&c, 14);
    b->m_accel = VecDotShift(&c, &a, 17);
    b->m_accel = (b->m_accel << 12) / b->m_dt;
    VecCopyL(&b->m_2AC, &b->m_velocity);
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
