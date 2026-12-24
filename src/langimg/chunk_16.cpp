#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-17-langimg-chunk16.md). */

extern "C" {
void func_8002E548(Bike *b);
void func_800630D8(Bike *b);
void func_80063848(Bike *b, Bike *s);
void func_80098418(MATRIX *m, SVECTOR *angles);
Vector3 *func_80099D74(Vector3 *v, int shift);

void func_800990E8(Vector3 *v, int sh);
int func_80099C20(Vector3 *a, Vector3 *b, int shift); // a dot product
int func_8006BBC4(AnimChan *c, int dt);
int abs(int x);
int func_80032A14(Bike *b);
int func_80030D70(Bike *b);
void func_80031500(Bike *b);
Vector3 *func_80022D20(Vector3 *out, Vector3 *in);
void func_80022D44(Vector3 *v, int shift, int a, int b);
void func_80023140(Vector3 *v, int len, int shift);
Vector3 *func_800995C4(Vector3 *v, int a);
Vector3 *func_800996D4(Vector3 *d, int k, Vector3 *s);
Vector3 *func_8009975C(Vector3 *d, Vector3 *s, int k);
Vector3 *func_800997A4(Vector3 *d, Vector3 *s);
Vector3 *func_80099D48(Vector3 *v, int shift);
Vector3 *func_80099DCC(Vector3 *d, Vector3 *s, int k);
void func_80033280(Bike *b);
void func_800333F8(Bike *b, Vector3 *p, SVECTOR *r);
int func_800334B0(Bike *b);
void func_800334E8(Bike *b, Bike *s);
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
static inline void LinkCopy(BikeLink *d, BikeLink *s) {
    d->m_00 = s->m_00;
    d->m_04 = s->m_04;
    d->m_08 = s->m_08;
    d->m_0C = s->m_0C;
    d->m_10 = s->m_10;
    VecCopyL(&d->m_14, &s->m_14);
    d->m_20 = s->m_20;
    d->m_24 = s->m_24;
    d->m_28 = s->m_28;
    VecCopyL(&d->m_2C, &s->m_2C);
    d->m_38 = s->m_38;
    d->m_3C = s->m_3C;
    d->m_40 = s->m_40;
    d->m_44 = s->m_44;
    d->m_48 = s->m_48;
    d->m_4C = s->m_4C;
    d->m_50 = s->m_50;
    d->m_54 = s->m_54;
    d->m_58 = s->m_58;
    d->m_5C = s->m_5C;
    d->m_60 = s->m_60;
    d->m_64 = s->m_64;
    d->m_68 = s->m_68;
}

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
 * aligned), and func_80022D20 called through a void alias (241). */
// A byte field read signed (lb), as the original's
#define S8(f) (*(s8 *)&(f))
#define CLAMP16(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

/* The bike's velocity blended toward its heading and slowed, then the
 * values at 0x39C, 0x3AC, 0x394 and 0xCC set from the speed, the slide
 * and the motor's tables. */
void func_800997A4_void(Vector3 *d, Vector3 *s) __asm__("func_800997A4");
void func_80022D20_void(Vector3 *out, Vector3 *in) __asm__("func_80022D20");
void func_80031500(Bike *b) {
    int t = b->m_29C / (b->m_118 / 4096);
    int r = t < 0 ? 0 : (t > 0x1000 ? 0x1000 : t);
    int snd;
    Vector3 h, d, w, v, p50, p60, p70, p80, p90;
    int dot, q, lim, sc, f, force, e, a, c, ok;
    Motor *m;
    Vector3 *u;

    t = r;
    snd = func_80032A14(b);
    h = b->m_330;
    d = h;
    func_80099D48(&d, 14);
    dot = func_80099C20(&b->m_2A0, &d, 17);
    w = b->m_2A0;
    b->m_488 = 0;
    if (dot < 0x20000) {
        do {
            dot >>= 5;
        } while (0);
        func_800995C4(&w, CLAMP16(dot, 0, 0x1000));
    }
    {
        int k = 0x1000;

        if (b->m_58 != 1) {
            if (b->m_149) {
                if (b->m_58 != 0 && S8(b->m_4D8)) {
                    k = dot / 2;
                } else {
                    b->m_488 = 0;
                    goto set;
                }
            } else {
                k -= dot * 2;
            }
        }
        b->m_488 = k;
    set:;
    }
    b->m_488 = CLAMP16(b->m_488, 0, 0x1000);
    func_80099DCC(&v, &h, 8);
    func_800997D0(&w.vx, &v.vx);
    w.vy = 0;
    func_800990E8(&w, 26);

    m = b->m_motor;
    {
        int p = m->m_124;

        if (b->m_58 == 1 && b->m_4D9) {
            p = p * 3 / 2;
        }
        q = m->m_126 + (p - m->m_126) * t / 4096;
    }
    if ((m->m_20 & 1) && b->m_48C != 0 && b->m_48C != 3) {
        q = q * 0x4CC / 4096;
    } else {
        if (b->m_5CC->m_10 == 0) {
            b->m_484 += b->m_298;
            if (b->m_58 == 3) {
                q = q * 0x1666 / 4096;
            } else {
                q = q * 0x385 / 4096;
            }
        } else if (b->m_5CC->m_14 != b->m_5CC->m_18) {
            b->m_484 += b->m_298;
            if (b->m_484 > 300) {
                q = q * 0x4CC / 4096;
            }
        } else {
            b->m_484 = 0;
        }
    }
    sc = 0x1000;
    if (b->m_29C < 0x4000) {
        sc = b->m_29C / 4;
    }
    f = q * b->m_298 / 1000;
    e = func_80030D70(b);
    a = 0;
    if (S8(b->m_2E3)) {
        a = 0x1000 - (b->m_2EC << 12) / 1000;
        if (b->m_5CC->m_00 & 4) {
            a = -a;
        }
        a = MULSHIFT(a, b->m_motor->m_120, 12);
    }
    c = 0;
    if (S8(b->m_416) && b->m_58 == 2) {
        c = b->m_424 * 0xB33 / 4096;
        c = MULSHIFT(c, b->m_motor->m_120, 12);
    }
    force = (b->m_46C + e + a + c) * f;
    if (sc != 0x1000) {
        force = MULSHIFT(force, sc, 12);
    }

    if (S8(b->m_4DA)) {
        if (b->m_29C >= 0x1000) {
            v = b->m_2A0;
            func_80023140(&v, 0x4000000, 17);
            if (b->m_518 == 0) {
                b->m_46C = -b->m_46C;
                func_80022D20_void(&p50, &b->m_2A0);
                if (func_80099C20(&p50, &h, 26) > 0) {
                    func_800997A4_void(&p60, &p50);
                    VecCopyL(&p50, &p60);
                }
                func_800990E8(&p50, 26);
                VecCopyL(&b->m_51C, &p50);
            }
            u = &b->m_45C;
            func_800996D4(&p80, 10 - b->m_518, u);
            func_8009975C(&p90, &b->m_51C, 11 - b->m_518);
            func_8009975C(&p70, &p80, 11 - b->m_518);
            func_80099898(&p50, &p70, &p90);
            VecCopyL(u, &p50);
            func_800990E8(u, 26);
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
        if (b->m_F0 > 0 && (u = &b->m_45C, b->m_F2)) {
            Vector3 *n = u;
            int k;

            v = h;
            p50.vx = v.vz;
            p50.vy = 0;
            p50.vz = -v.vx;
            k = func_80099C20(n, &p50, 26);
            if ((b->m_F2 < 0 && k > 0) || (b->m_F2 > 0 && k < 0)) {
                VecCopyL(n, &v);
                b->m_45C.vy = 0;
                func_800990E8(n, 26);
            }
            if ((b->m_F2 < 0 && b->m_46C > 0) || (b->m_F2 > 0 && b->m_46C < 0)) {
                b->m_46C = 0;
            } else if (abs(force) >= 0x418A) {
                func_80022D44(n, 26, force * 4, 26);
                b->m_45C.vy = 0;
                func_800990E8(n, 26);
            }
        } else if (u = &b->m_45C, abs(force) >= 0x418A) {
            func_80022D44(u, 26, force * 4, 26);
            b->m_45C.vy = 0;
            func_800990E8(u, 26);
        }
    }

    u = &b->m_45C;
    ok = b->m_motor->m_20 & 8;
    ok = !ok;
    if (b->m_58 == 1) {
        ok = 0;
    }
    if (ok && b->m_5CC->m_10) {
        int k = func_80099C20(&w, u, 26) >> 14;
        int g;

        k = CLAMP16(k, -0x1000, 0x1000);
        g = (0x1000 - k) / 2;
        m = b->m_motor;
        if (m->m_16C && b->m_58 == 2) {
            int n = m->m_185[m->m_170].m_00;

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
        lim = g * 2;
        if (b->m_58 == 0 && b->m_29C < 0xA000) {
            lim = g * b->m_29C / 40960 * 2;
        }
        lim = ((0x1000 - lim) >> 1) + 0x800;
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
            if (b->m_5CC->m_10 == 0 && b->m_58 == 1) {
                int dd = (0x1000 - o) / 16;

                if (dd < 64) {
                    dd = 64;
                }
                if (o + dd > 0x1000) {
                    dd = 0x1000 - o;
                }
                func_800995C4(&b->m_2A0, 0x1000 - dd);
                func_8002E548(b);
                b->m_470 += dd;
            } else {
                func_800995C4(&b->m_2A0, b->m_470);
                func_8002E548(b);
                b->m_470 = 0x1000;
            }
        }
    }

    m = b->m_motor;
    v = w;
    {
        int z = m->m_130;

        if (z <= 0) {
            sc = r * 2;
            sc = CLAMP16(sc, m->m_128, m->m_12C);
            if (b->m_500) {
                sc += -b->m_500 * 61 / 4096;
                sc = CLAMP16(sc, 0, 0xFD7);
            }
        } else {
            int hi = m->m_12C;
            int k = m->m_132;
            int lo = m->m_128;

            if (b->m_500) {
                hi += -b->m_500 * 61 / 4096;
                hi = CLAMP16(hi, 0, 0xFD7);
            }
            if (r < z) {
                sc = lo + (hi - lo) * k / 4096 * t / z;
            } else if (k < 0x1000) {
                sc = hi - (hi - (lo + k * (hi - lo) / 4096)) * (0x1000 - r) / (0x1000 - z);
            } else {
                sc = hi;
            }
        }
    }
    if (b->m_454) {
        sc = m->m_134;
    }
    func_800995C4(&w, sc);
    p50 = b->m_45C;
    func_800995C4(&p50, 0x1000 - sc);
    func_800997D0(&w.vx, &p50.vx);
    if (b->m_5CC->m_10) {
        int k;

        p60.vx = v.vz;
        p60.vy = 0;
        p60.vz = -v.vx;
        k = func_80099C20(&p60, &w, 26) >> 10;
        k = CLAMP16(k, -0x3333, 0x3333);
        m = b->m_motor;
        if (m->m_138) {
            k = MULSHIFT(k, 0x1000 - m->m_138, 12);
        }
        b->m_3AC += k;
        if (b->m_58 == 1 && !b->m_4D9) {
            int x = MULSHIFT(k, b->m_29C, 16) * 1000 / b->m_298;

            if (abs(x) > m->m_4C) {
                b->m_4D9 = 1;
            }
        }
    }
    {
        int k, rr, z, y;

        p60.vx = b->m_45C.vz;
        p60.vy = 0;
        p60.vz = -b->m_45C.vx;
        k = func_80099C20(&w, &p60, 26) >> 14;
        m = b->m_motor;
        rr = CLAMP16(r, 0x333, 0xF33);
        z = m->m_144 * (0x1000 - rr) / 4096 + 0x1000;
        k = MULSHIFT(k, z, 12);
        k = CLAMP16(k, -0x1000, 0x1000);
        if (b->m_58 == 0 && snd) {
            k = MULSHIFT(k, 0x1000 - snd / 2, 12);
        }
        if (b->m_F0) {
            k = k * (0x1000 - (b->m_F0 << 12) / 1000) / 4096;
        }
        y = -k * m->m_110 / 4096;
        if (b->m_F0) {
            y = (b->m_39C + y) / 2;
        }
        if (b->m_58 == 1 && b->m_29C < 0x10000) {
            y = (b->m_39C + y) / 2;
        }
        if (S8(b->m_4DA)) {
            y = b->m_39C - b->m_39C / (11 - b->m_518);
        }
        if (b->m_58 == 0 && b->m_29C < 0xA000) {
            y = y * b->m_29C / 40960;
        }
        y = CLAMP16(y, -b->m_motor->m_110, b->m_motor->m_110);
        if (m->m_20 & 1) {
            func_8006BBC4(&b->m_49C, b->m_298);
            b->m_39C = y;
            if (b->m_49C.m_00) {
                b->m_39C = y + b->m_49C.m_00 * b->m_498 / 4096;
            }
        } else {
            b->m_39C = y;
        }
    }
    {
        int dl, d2, o, x;

        p70.vx = h.vz;
        p70.vy = 0;
        p70.vz = -h.vx;
        func_80099D48(&p70, 14);
        dl = func_80099C20(&w, &p70, 26);
        b->m_440 = dl;
        if (b->m_58 == 0 && !S8(b->m_4DA) && b->m_29C > 0xA000 && abs(dl) >= 0x99A) {
            b->m_54->m_187 = -4;
        }
        if (b->m_motor->m_20 & 1) {
            b->m_F8 = b->m_49C.m_00 * b->m_498 / 4096;
        } else {
            b->m_F8 = 0;
        }
        d2 = func_80099C20(u, &p70, 26);
        x = MULSHIFT(0x1000 - snd, dl, 12) + MULSHIFT(snd, d2, 12);
        if (b->m_F0) {
            x = x * (0x1000 - (b->m_F0 << 12) / 1000) / 4096;
        }
        if ((b->m_motor->m_20 & 1) && b->m_48C != 0 && b->m_48C != 3) {
            x = CLAMP16(x, -0x80, 0x80);
        }
        b->m_394 += x * 16;
        m = b->m_motor;
        o = (b->m_46C << 12) / m->m_120;
        o = CLAMP16(o, -0x1000, 0x1000);
        {
            int z = 0x1000 - b->m_29C / 30;

            if (z < 0) {
                z = 0;
            }
            o = o * z / 4096;
        }
        if (abs(b->m_440) > 16) {
            int n = b->m_440 * 3 / 4;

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
        b->m_CC = (b->m_CC + m->m_100 * o / 4096) / 2;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_16", func_80031500);
#endif

#ifdef NON_MATCHING
/* 39 off, 539 instructions as the original's. The clamps are nested ?:s
 * (the power into its own variable, the low end of hi through hi), the
 * three flag bytes read through S8() and the targets stored in each arm
 * (one store after cross-jumping). Left: the original copies the motor
 * after its load (addu $a2, $a0 in the m_16C test's delay slot) and reads
 * its 0x13C through the copy, in the m_58 == 2 and == 1 arms; GCSE's PRE
 * makes that copy for a second b->m_motor load, but its copy propagation
 * then takes it away. And the ratio's registers at the start. */
/* The engine sound channel's range from the speed and the motor, its
 * target set by the bike's state; the wheelie and slide flags at 0x4D8 and
 * 0x4D9, the flag 0x4DA when one ends. */
int func_80032A14(Bike *b) {
    int s = b->m_29C / (b->m_118 / 4096);
    int r = s < 0 ? 0 : (s > 0x1000 ? 0x1000 : s);
    int t = r;
    int lo, hi, f;

    do {
        lo = 0;
    } while (0);
    hi = 0x1000;
    if (b->m_58 == 2) {
        Motor *m = b->m_motor;

        lo = m->m_13A;
        if (m->m_16C) {
            int k = m->m_185[m->m_170].m_00;

            if (k == 1) {
                lo += 0x199;
            } else if (k == 2) {
                lo += 0x333;
            }
        }
        hi = m->m_13C;
    } else if (b->m_58 == 1) {
        Motor *m = b->m_motor;

        lo = m->m_13A;
        if (m->m_16C) {
            int k = m->m_185[m->m_170].m_00;

            if (k == 1) {
                lo += 0xA3;
            } else if (k == 2) {
                lo += 0x147;
            }
        }
        if (!b->m_4D9) {
            int d = (m->m_13C - lo) * t / 4096;
            int q = (b->m_46C << 12) / m->m_120;

            int c = q < -0x1000 ? -0x1000 : (q > 0x1000 ? 0x1000 : q);

            d = d * abs(c) / 4096;
            lo += d;
        }
        hi = m->m_13C;
    } else if (b->m_58 == 0) {
        Motor *m = b->m_motor;

        if (m->m_20 & 1) {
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
            if ((b->m_14F & 2) || (b->m_14F & 1)) {
                hi = r;
                hi = hi < 0x800 ? 0x800 : (m->m_13C < hi ? m->m_13C : hi);
            } else if (D_800C5E14->m_378->m_10->m_state == 7 && b->m_F0 > 0 && b->m_F2) {
                hi = r;
                hi = hi < 0x800 ? 0x800 : (m->m_13C < hi ? m->m_13C : hi);
            }
            lo = m->m_13A;
        }
    }
    if ((b->m_motor->m_20 & 4) && r > 0x1000) {
        b->m_47C -= b->m_298;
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
        if (b->m_14A) {
            b->m_4D9 = 1;
        } else if (b->m_4D9) {
            Vector3 w;

            w.vy = 0;
            w.vx = b->m_2A0.vz;
            w.vz = -b->m_2A0.vx;
            func_800990E8(&w, 17);
            if (abs(func_80099C20(&b->m_330, &w, 17) >> 14) < 0x100) {
                b->m_4D9 = 0;
            }
        }
    } else if (b->m_118 / 2 < b->m_29C && b->m_14A) {
        if (abs(b->m_39C) >= 0xCCD && !b->m_2DD) {
            b->m_4D9 = 1;
        }
    } else if (!b->m_14A) {
        if (b->m_4D9 && b->m_118 / 3 < b->m_29C) {
            b->m_4DA = 1;
        }
        b->m_4D9 = 0;
    }
    if (b->m_58 == 0) {
        if (b->m_118 / 3 < b->m_29C && b->m_2DF) {
            if (abs(b->m_39C) >= 0x99A && !b->m_2E1) {
                b->m_4D8 = 1;
                b->m_4D4 = 0;
            }
        } else if (!b->m_2DF) {
            if (S8(b->m_4D8)) {
                b->m_4DA = 1;
            }
            b->m_4D8 = 0;
        }
        if (S8(b->m_4D8)) {
            b->m_4D4 += b->m_298;
            if (b->m_4D4 >= 0x1C3) {
                b->m_4D8 = 0;
                b->m_4DA = 1;
            }
        }
    } else if (b->m_58 != 1) {
        Motion *mo = b->m_5CC;

        if (mo->m_10) {
            if (b->m_29C > 0x400 && b->m_2DF && abs(b->m_39C) >= 0x334) {
                b->m_4D8 = 1;
            } else if (!(mo->m_00 & 0x80) || !b->m_149) {
                if (S8(b->m_4D8)) {
                    b->m_4D8 = 0;
                }
            }
        } else {
            b->m_4D8 = 0;
        }
    }
    f = 0;
    if ((b->m_14F & 2) || (b->m_14F & 1)) {
        if (b->m_480 >= 0x97) {
            f = 1;
        }
        b->m_480 += b->m_298;
    } else {
        b->m_480 = 0;
    }
    if (D_800C5E14->m_378->m_10->m_state == 7 && b->m_F0 > 0 && b->m_F2) {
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
        if (b->m_58 != 0) {
            if (b->m_58 == 2) {
                b->m_4B8.m_08 = 0x51E;
            } else if (b->m_58 == 1) {
                b->m_4B8.m_08 = 0x2E1;
            } else {
                b->m_4B8.m_08 = 0x400;
            }
        } else {
            b->m_4B8.m_08 = 0x266;
        }
    }
    if (b->m_4B8.m_04 < lo) {
        b->m_4B8.m_04 = lo;
    }
    if (hi < b->m_4B8.m_04) {
        b->m_4B8.m_04 = hi;
    }
    b->m_4B8.m_0C = 0x800;
    func_8006BBC4(&b->m_4B8, b->m_298);
    return b->m_4B8.m_00;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_16", func_80032A14);
#endif

void func_80033280(Bike *b) {
    if (!b->m_58 && b->m_motor->m_16C && b->m_29C > 0x3000) {
        int t = b->m_504 += b->m_298;
        int k = b->m_motor->m_185[b->m_motor->m_170].m_00;

        if (k == 0) {
            if (t <= 59999) {
                b->m_500 = 0x1000;
            } else if (t <= 119999) {
                b->m_500 = 0x1000 - ((t / 60 - 1000) << 13) / 1000;
            } else {
                b->m_500 = -0x1000;
            }
        } else if (k == 2) {
            if (t > 119999) {
                b->m_500 = 0x1000;
            } else {
                b->m_500 = ((t / 60) << 12) / 1000 - 0x1000;
            }
        } else {
            b->m_500 = 0;
        }
    }
}

void func_800333F8(Bike *b, Vector3 *p, SVECTOR *r) {
    u16 e;

    VecCopyL(&b->m_pos, p);
    *(SVECTOR *)&b->m_rx = *r;
    func_80024584(b);
    func_8002E548(b);
    e = b->m_motor->m_26;
    b->m_gear = 0;
    b->m_clutch = 2;
    b->m_3F4 = 1;
    b->m_61 = 1;
    b->m_110 = 0;
    b->m_F4 = 0;
    b->m_2BC = e;
    func_800630D8(b);
    b->m_40C = 1;
    b->m_2C0 = 0;
    b->m_2F0 = 0x1000;
}

int func_800334B0(Bike *b) {
    if (b->m_58 == 3) {
        return 0;
    }
    return b->m_29C > b->m_motor->m_upshift[b->m_gear];
}

void func_800334E8(Bike *b, Bike *s) {
    SVECTOR r, a;

    VecCopyL(&b->m_pos, &s->m_pos);
    func_80098418(s->m_34, &a);
    r = a;
    *(SVECTOR *)&b->m_rx = r;
    LinkCopy(&b->m_1B4, &s->m_1B4);
    func_80024584(b);
    VecCopyL(&b->m_78, &s->m_78);
    func_80099D74(&b->m_78, 5);
    VecCopyL(&b->m_5C8->m_04, &b->m_78);
    func_80063848(b, s);
    b->m_61 = 1;
}
