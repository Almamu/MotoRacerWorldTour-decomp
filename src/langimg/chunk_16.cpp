#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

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
Vector3 *VecPerpY(Vector3 *out, Vector3 *in);
void VecTurnSide(Vector3 *v, int shift, int a, int b);
void VecScaleToLength(Vector3 *v, int len, int shift);
void MotoTyreWear(CobjetMotoHumain *b);
void MotoPlaceAt(CobjetMotoHumain *b, Vector3 *p, SVECTOR *r);
int MotoShouldShiftUp(CobjetMotoHumain *b);
void MotoPlaceFrom(CobjetMotoHumain *b, CobjetMotoHumain *s);
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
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
    VecCopyL(&d->m_n1, &s->m_n1);
    d->m_d1 = s->m_d1;
    d->m_s1 = s->m_s1;
    d->m_frac = s->m_frac;
    VecCopyL(&d->m_n2, &s->m_n2);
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

#ifdef NON_MATCHING
/* Written from the asm and parked: 1078 of 1349 instructions differ, but
 * nearly all of it is registers (the bike in $s3, the original's $s4): the
 * original keeps the velocity's address in two saved registers ($s7, and a
 * copy in $s3 that's later the address of a stack vector), so the sound
 * value from func_80032A14 is spilled to 0xA0 and the frame is 8 bytes
 * larger. Left in the shape (35 runs): the 0x45C pointer set again after
 * the if/else chain, copies of the motor and of its m_130 made for the
 * blend, the clamp of the doubled speed ratio (the bound loaded into the
 * result first). Group 2o: the clamp's m_110 read through b->m_motor
 * again, so it is loaded again (lh) as in the original (252 to 244
 * aligned), and VecPerpY called through a void alias (241). Group D8:
 * the motor read through b->m_motor at every use, no local (205). Group
 * D14 (185): the slide's time divided by 4000 (the original's sra 8), the
 * gate stored in each arm (one store after cross-jumping), the clamped
 * factor in a local before VecMulFix and the steering's c in one MULSHIFT.
 * Group D41 (25 aligned, 1346 built): the blend's divisor m_130 read again
 * (z2: the original's copy in $t1, which makes the block copies' scratch
 * registers $t3-$t5), lim from g * 2 in two statements with g scaled in
 * place, the speed ratio's clamp on a copy (rr = r), and the yaw's step in
 * dl (the variable reused, shifted in place). Group D41b (2 aligned, 1348
 * built): u set in the last arm's body, not before its test, and the
 * spin arm's n set in its body with its later uses written &b->m_turnDir
 * (both computed before the tests, GCSE's PRE found the join's u redundant
 * and hoisted it to the m_4DA arm's entry); the VecDivTo calls in the
 * original's order with &p50 and &p70 in pointers set before VecMulToK
 * (the original's $s3 and $s2: without them the swap frees a saved
 * register and snd is no longer spilled); and the m_20 test through a
 * block local (fl), which gives its load $v0 ahead of the motor's. Left:
 * the spin arm's pointer is computed into $s5 and copied to $s1 in the
 * original (n = u there makes CSE use u throughout, and its two tails are
 * then cross-jumped with the last arm's). */

/* The bike's velocity blended toward its heading and slowed, then the
 * values at 0x39C, m_yawStep, m_yaw and 0xCC set from the speed, the slide
 * and the motor's tables. */
void VecNegToV(Vector3 *d, Vector3 *s) __asm__("VecNegTo");
void func_80022D20_void(Vector3 *out, Vector3 *in) __asm__("VecPerpY");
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
                    VecCopyL(&p50, &p60);
                }
                VecSetLength64(&p50, 26);
                VecCopyL(&b->m_51C, &p50);
            }
            u = &b->m_turnDir;
            q = &p50;
            s = &p70;
            VecMulToK(&p80, 10 - b->m_518, u);
            VecDivTo(s, &p80, 11 - b->m_518);
            VecDivTo(&p90, &b->m_51C, 11 - b->m_518);
            VecAddTo(q, s, &p90);
            VecCopyL(u, &p50);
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
            Vector3 *n = &b->m_turnDir;
            int k;

            v = h;
            p50.vx = v.vz;
            p50.vy = 0;
            p50.vz = -v.vx;
            k = VecDotShift(n, &p50, 26);
            if ((b->m_spin < 0 && k > 0) || (b->m_spin > 0 && k < 0)) {
                VecCopyL(&b->m_turnDir, &v);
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
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_16", MotoTurn);
#endif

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

    VecCopyL(&b->m_pos, p);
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

    VecCopyL(&b->m_pos, &s->m_pos);
    MatAngles(s->m_34, &a);
    r = a;
    *(SVECTOR *)&b->m_rx = r;
    LinkCopy(&b->m_1B4, &s->m_1B4);
    MotoPlace(b);
    VecCopyL(&b->m_lastPos, &s->m_lastPos);
    VecShl(&b->m_lastPos, 5);
    VecCopyL(&b->m_lastState->m_pos, &b->m_lastPos);
    func_80063848(b, s);
    b->m_61 = 1;
}
