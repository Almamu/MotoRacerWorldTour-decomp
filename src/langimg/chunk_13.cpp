#include "common.h"
#include "match.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "langimg/collision.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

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

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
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
        VecCopyL(p, &t);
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
    VecCopyL(n, &m);
    return r;
}

#ifdef NON_MATCHING
// Called for their side effect; declared void so $v0 is free around them
void VecNegToV(Vector3 *d, Vector3 *s) __asm__("VecNegTo");
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");
/* 1209 of 1390 instructions differ, 23 aligned (1391 built) since group X2:
 * VecNegTo, VecDivTo, VecSubTo and VecAddTo called through void aliases
 * (56 aligned before). Since group X1:
 * the next state read as b->m_nextState at each use, no local for it
 * (MotoPoseParts's finding). 961 off, 67 aligned before (on main the 42
 * below had drifted to 67). Earlier: 961 of 1390, 42 aligned (1189 off, 78 aligned before
 * group 1x's greedy sweep: the two vector helpers called as void, a do and
 * a split). Group D20b, 23 to 19 aligned: a copy of a (aa, OPAQUE) for the limit's test and
 * the other arm's difference, the original's $a3. Left: the store to 0x424 and the vectors'
 * addresses around VecMulToK, and two nops near the end. */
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
        VecCopyL(&b->m_frontNormal, &nf);
        b->m_frontGroundY = pf.vy;
    }
    if (nb.vy > 0) {
        VecCopyL(&b->m_rearNormal, &nb);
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
            VecCopyL(&h, &b->m_frontNormal);
            h.vy = 0;
            VecSetLength(&h, 12);
            VecSubToV(&t, &b->m_frontWheel, &b->m_3C4);
            VecCopyL(&d, &t);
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
            pi = &i;
            pt = &t;
            VecMulToK(pi, (dt >= 0 ? dt : -dt) * (s >= 0 ? s : -s) / 4096, &h);
            VecDivToV(pt, pi, 0x1000);
            VecAddToV(pi, &b->m_frontWheel, pt);
            VecCopyL(&b->m_frontWheel, &i);
            j = b->m_frontWheel;
            VecShr(&j, 5);
            if (MotoGroundAt(b, (CollPos *)b->m_frontColl, &j, &k, b->m_frontGroundY, 1)) {
                VecCopyL(&nf, &k);
                VecShr(&nf, 14);
                VecCopyL(&b->m_frontNormal, &nf);
                VecCopyL(&pf, &j);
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
            VecCopyL(&b->m_nextState->m_pos, &m);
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
                    VecCopyL(&b->m_frontWheel, &b->m_3C4);
                    VecCopyL(&b->m_3DC, &b->m_frontWheel);
                    b->m_nextState->m_pos.vy += st;
                    VecSubToV(pt, &b->m_frontWheel, &b->m_nextState->m_pos);
                    VecSubToV(ph, &b->m_nextState->m_pos, pt);
                    VecCopyL(&b->m_rearWheel, &h);
                    b->m_pitchTorque.vx += st / 3;
                    VecNegToV(&t, &b->m_velocity);
                    VecDivToV(&h, &t, 2);
                    VecCopyL(&b->m_velocity, &h);
                    if (MotoForwardSpeed(b, 0) < 0x4000) {
                        VecMulToK(&h, -4, &b->m_330);
                        VecCopyL(&b->m_velocity, &h);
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
                        VecCopyL(&b->m_velocity, &t);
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
                    VecCopyL(&h, &i);
                }
                if (b->m_nextState->m_frontDown) {
                    VecCopyL(&b->m_velocity, &h);
                    VecScaleToLength(&b->m_velocity, 0x10000, 24);
                } else {
                    VecCopyL(&b->m_velocity, &h);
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
            } else if (b->m_52C[2] && b->m_frontGroundY >= b->m_frontWheel.vy &&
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
            } else if (b->m_52C[3] && b->m_rearGroundY >= b->m_rearWheel.vy &&
                       b->m_rearGroundY - 0xAAAA < b->m_rearWheel.vy) {
                b->m_52C[3] = 0;
            }
            if (b->m_52C[2] && old24C < b->m_frontGroundY) {
                b->m_frontGroundY = old24C;
                VecCopyL(&b->m_frontNormal, &o254);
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
                VecCopyL(&b->m_rearNormal, &o260);
                if (b->m_rearWheel.vy < b->m_frontWheel.vy) {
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
                    int mid = b->m_nextState->m_pos.vy;
                    int o = b->m_rearWheel.vy;

                    do {
                        b->m_rearWheel.vy = mid - (b->m_frontWheel.vy - mid);
                    } while (0);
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
            VecCopyL(&b->m_3B8, &b->m_frontNormal);
        } else {
            VecCopyL(&b->m_3B8, &b->m_rearNormal);
        }
        if (b->m_58 && moved) {
            int a;

            VecSubToV(&i, &b->m_frontWheel, &b->m_rearWheel);
            VecCopyL(&t, &i);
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
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_13", MotoGroundContacts);
#endif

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
