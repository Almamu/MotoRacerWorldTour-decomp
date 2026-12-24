#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-15-langimg-chunk14.md). */

extern "C" {
int func_8009923C(Vector3 *v);
void func_80023140(Vector3 *v, int len, int shift);
void func_800990E8(Vector3 *v, int sh);
Vector3 *func_80099D48(Vector3 *v, int shift);
int func_80099C20(Vector3 *a, Vector3 *b, int shift); // a dot product
void func_80023004(Vector3 *v, Vector3 n);
Vector3 *func_800997A4(Vector3 *a, Vector3 *b);
Vector3 *func_80099B60(Vector3 *out, Vector3 *a, Vector3 *b, int shift); // a cross product
Vector3 *func_80022D20(Vector3 *out, Vector3 *in);
void func_80098F94(Vector3 *v, int shift);
void func_80022D44(Vector3 *v, int shift, int a, int b);
int abs(int x);
int sprintf(char *s, const char *f, ...);
int func_800A6850(int x);
void func_8006ABD4(void *c, int id);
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
Text14 *func_8006AA30(void *c, int a, char *s, int d, int e, int f, int g);
// Its settings
struct Opts14 {
    u8 m_00[0x110];
    int m_110;
};
extern Opts14 *D_800BC884;
extern void *D_800CB478;
extern int D_800D5F40;
extern char D_800D4798; // the sign, then the text
extern char D_800C4D4C[];
extern char D_800C4D54[];

void func_8002D700(Bike *b, int v);
void func_8002D870(Bike *b, int a1, int a2);
void func_8002E548(Bike *b);
int func_8002CED4(Bike *b, Vector3 *v, Vector3 n, int k, int f);
int func_8002D1EC(Bike *b, Vector3 *v, Vector3 n);
void func_8002D3C0(Bike *b, int a, int c);
int func_80063A04(Bike *b);
int func_80063A30(Bike *b);
int func_80051578(BikeOwner *o);
Vector3 *func_800995C4(Vector3 *v, int len);
extern int D_800D5F30;
int func_8002E684(Bike *b, Motion *m);
void func_8002E7E4(Bike *b, int v);
void func_8002E7EC(Bike *b);
void func_8002E85C(Bike *b, Vector3 *a, Vector3 *c);
void func_8002E984(Bike *b, int *p, int k);
void func_8002EBC0(Bike *b);
void func_8002F328(Bike *b);
int func_80097A68(int a, int shift, int b);
Vector3 *func_800994F0(Vector3 *v, int a, int shift);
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

void func_8002D700(Bike *b, int v) {
    Game *g = D_800C5E14;
    int k = b->m_43;

    if (!g->m_304 && D_800D5F40 != 2 && D_800D5F40 && g && k != -1) {
        char sign = '+';
        int col = 0xFF00;
        int n;

        if (v < 0) {
            v = -v;
            col = 0xFF;
            sign = '-';
        }
        D_800D4798 = sign;
        n = func_800A6850(v);
        if (D_800BC884->m_110) {
            if (n < 6) {
                return;
            }
            sprintf(&D_800D4798 + 1, D_800C4D4C, n);
        } else if (n >= 4) {
            sprintf(&D_800D4798 + 1, D_800C4D54, n);
        }
        if (n >= 6) {
            Text14 *t;

            func_8006ABD4(D_800CB478, k + 1);
            t = func_8006AA30(D_800CB478, D_800C5E14->m_C4[k], &D_800D4798, 0x800000, 0x38, col,
                              k + 1);
            if (t) {
                t->m_4A = 18;
                t->m_3C = 16;
                t->m_04 = 2000;
                t->m_44 = 2;
            }
        }
    }
}

#ifdef NON_MATCHING
static inline void SVecZero(SVECTOR *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

/* The bike's state on the ground stepped (3 of 822 instructions
 * differ, 3 aligned, docs/matching/issue-15-langimg-chunk14.md): its
 * landing measured (the fall's slope at 0x50C, the shake at 0x5E),
 * whether it crashes (0x187 of its owner: -1 or -2), the lean at 0x42A
 * from the landing's slope, then func_8002D3C0, and on the ground the
 * suspension's grip handed to func_8002CED4 (on both wheels) or
 * func_8002D1EC (on one). The wheels' fractions: the first in a
 * variable of its own (q, so that it stays local to the block) and each
 * divisor in its own (t, u). The velocity's address (v) is behind a
 * scheduling barrier (below), so that it stays right after the second
 * division and the halving's sra goes in the m_58 == 2 test's delay
 * slot. Left: that test's m_58 and 2 have each other's registers ($a1
 * and $v1 for $v1 and $a1): local alloc takes the 2 first (the shorter
 * life), where the original's must have been loaded before m_58. The
 * second argument is copied into a
 * local for func_8002D3C0 (the two arguments' saved registers come out
 * as the original's). The second normal's sum is in a block of its own,
 * so its address is taken after the call (an inline's parameter would
 * be computed before it and kept in $s0), with an unused vector before
 * it so that it lands at 0x40, past the 0x30 the argument copy for
 * func_8002D1EC takes again. */
void func_8002D870(Bike *b, int a1, int a2) {
    Vector3 n;
    Motion *m, *m2;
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
        } else if (b->m_5CC->m_10) {
            if (b->m_3A5 && b->m_29A) {
                b->m_29A = 300;
            }
            b->m_3A8 = 0;
            b->m_3A5 = 0;
        }
        if (b->m_29C < b->m_118 / 3) {
            b->m_3A5 = 0;
        }
        b->m_3A8 += b->m_298;
    }
    m = b->m_5D0;
    b->m_144 = 0;
    if (m->m_14 && m->m_18) {
        m->m_10 = 1;
    } else if (m->m_14 || m->m_18) {
        m->m_10 = 1;
    } else {
        m->m_10 = 0;
    }
    if (!b->m_5D0->m_10) {
        if (b->m_5CC->m_10 && b->m_5C8->m_10) {
            b->m_430 = 0;
        }
        b->m_430 += b->m_298;
        if (!b->m_5D0->m_10) {
            goto done;
        }
    }
    {
        int on = 0;
        int k = -1;
        int lim3;

        if (!b->m_5CC->m_10) {
            b->m_43C = 1;
            b->m_438 = 0;
            b->m_434 = 0;
            if (b->m_29C) {
                b->m_50C = ((b->m_2A0.vy >> 5) << 12) / b->m_29C;
            } else {
                b->m_50C = 0;
            }
            if (b->m_58) {
                b->m_508 = b->m_3B4;
                if (b->m_508 < -0xE66 && b->m_2A0.vy < -0xA0000 && b->m_430 > 300) {
                    on = 1;
                    k = -2;
                }
            }
        }
        if (b->m_43C && b->m_5D0->m_14 && b->m_5D0->m_18) {
            int x;
            u8 kind;

            b->m_43C = 0;
            b->m_434 = 0;
            if (b->m_430 > 200) {
                b->m_5B = 1;
            }
            x = abs(b->m_50C) * (b->m_29C / 4096) / 8 * 255 / 4096;
            if (x > 255) {
                x = 255;
            }
            b->m_5E = x;
            kind = b->m_58;
            b->m_514 = 0;
            b->m_510 = 0;
            b->m_42A = 0;
            if (b->m_58 && b->m_58 != 3) {
                int d = b->m_3B0 - b->m_508;
                int t = b->m_438 + b->m_298;
                int r = d * 1000 / t;
                int lim2;

                int lim = 15000;

                if (!D_800D5F30) {
                    lim = 27000;
                }
                Motor *mo1 = b->m_motor;

                if (mo1->m_16C && !mo1->m_185[mo1->m_170].m_01[0]) {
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

                    func_80099898(&sum, &b->m_254, &b->m_260);
                    VecCopyL(&n, &sum);
                    func_80098F94(&n, 12);
                    if (n.vy > 0xFE0 && abs(b->m_24C - b->m_250) < 0x4000) {
                        int ad = abs(d);

                        if (ad > 400) {
                            int dv = 0xC80;

                            if (d > 0) {
                                dv = 0x898;
                            }
                            b->m_42A = ((ad - 400) << 11) / dv;
                            b->m_42A = b->m_42A < 0 ? 0 : b->m_42A > 0x800 ? 0x800 : b->m_42A;
                        }
                    } else if (b->m_3B0 > 0 || b->m_24C < b->m_250) {
                        if (b->m_149 && b->m_430 > 200) {
                            b->m_42A = -abs(b->m_3B0);
                            b->m_42A = b->m_42A < -0x1000 ? -0x1000 : b->m_42A > 0 ? 0 : b->m_42A;
                        }
                    } else if (b->m_3B0 < 0 && b->m_430 > 200) {
                        int t = b->m_50C + b->m_3B0;

                        b->m_42A = abs(t) / 2 + abs(d * t / 2) / 4096;
                        b->m_42A = b->m_42A < 0 ? 0 : b->m_42A > 0x800 ? 0x800 : b->m_42A;
                    }
                    if (b->m_58 == 1) {
                        b->m_42A /= 8;
                    }
                    if (b->m_42A < 0) {
                        b->m_514 = -b->m_42A * 2;
                    } else {
                        b->m_510 = b->m_42A * 2;
                    }
                }
                lim2 = 1000;
                if (b->m_29C) {
                    lim2 = 6000 / b->m_29C / 4096;
                }
                lim2 = lim2 < 180 ? 180 : lim2 > 1000 ? 1000 : lim2;
                if (b->m_430 < lim2) {
                    on = 0;
                }
            }
            if (D_800C5E14->m_378->m_10->m_state == 5 &&
                (b->m_234.vy < 0x3333 || b->m_240.vy < 0x3333) && b->m_430 > 180) {
                on = 1;
                k = func_80099C20(&b->m_2A0, &b->m_330, 26) > 0 ? -1 : -2;
                if (!b->m_52A || (func_80063A04(b) != 6 && func_80063A30(b) != 6) ||
                    func_80051578(b->m_54)) {
                    on = 0;
                }
            }
        }
        lim3 = b->m_58 == 3 ? 2000 : 3000;
        if (on) {
            if ((u32)b->m_E8 < (u32)lim3) {
                on = 0;
            }
            if (on) {
                b->m_43C = 0;
                b->m_434 = 0;
                SVecZero((SVECTOR *)&n);
                b->m_54->m_187 = k;
            }
        }
        if (b->m_43C) {
            b->m_438 += b->m_298;
        } else {
            b->m_434 += b->m_298;
            if (b->m_434 < 0) {
                b->m_434 = 0;
            }
        }
    }
done:
    func_8002D3C0(b, a1, c2);
    m2 = b->m_5D0;
    if (m2->m_14 && m2->m_18) {
        if (b->m_58) {
            Vector3 *v;
            int h, f, g, r, t, q, u;

            {
                Vector3 unused, s;

                func_80099898(&s, &b->m_254, &b->m_260);
                VecCopyL(&n, &s);
            }
            func_80098F94(&n, 12);
            mo = b->m_motor;
            t = mo->m_AC - mo->m_C0 - mo->m_BC;
            q = ((b->m_5D0->m_1C - mo->m_BC) << 12) / t;
            u = mo->m_B0 - mo->m_C8 - mo->m_C4;
            r = ((b->m_5D0->m_20 - mo->m_C4) << 12) / u;
            /* The do { } while (0) is a scheduling barrier (its loop notes):
             * without it the scheduler leaves v last before the m_58 == 2
             * test, and reorg puts it in the branch's delay slot where the
             * original has the halving's sra. */
            do {
                v = &b->m_2A0;
            } while (0);
            q = 0x1000 - q;
            r = 0x1000 - r;
            h = (r + q) / 2;
            if (b->m_58 == 2) {
                g = 0x1000;
                if (mo->m_16C) {
                    if (D_800D5F40 == 4) {
                        g = 0x4CC;
                    } else {
                        int e = mo->m_185[mo->m_170].m_01[0];

                        if (!e) {
                            g = 0x800;
                        } else if (e == 1) {
                            g = 0x666;
                        } else {
                            g = 0x4CC;
                        }
                    }
                }
                if (b->m_29C < 0x6000 || h < 0xC00) {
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
                if (b->m_434 < 200 || n.vy > 0xF80) {
                    h = 0x80;
                }
            }
            if (b->m_415 && h > 0xAAA) {
                h = 0xAAA;
            }
            f = h < 0 ? 0 : h > 0x1000 ? 0x1000 : h;
            if (func_8002CED4(b, v, n, f, 0)) {
                func_8002E548(b);
            }
            if (b->m_434 < 400 && !b->m_54->m_187) {
                int a, t;

                if (b->m_3A4 && b->m_29C) {
                    b->m_3A4 = 0;
                    b->m_42A -= 0x1666000 / b->m_29C;
                }
                a = b->m_42A;
                if (a <= 0) {
                    t = b->m_29C * -a / 4096;
                    if (t >= 2) {
                        func_8002D700((Bike *)b->m_54, t);
                    }
                } else {
                    t = b->m_29C * a / 4096;
                    if (t >= 3) {
                        func_8002D700((Bike *)b->m_54, -t);
                    }
                }
                if (b->m_42A) {
                    func_800995C4(v, 0x1000 - b->m_42A);
                    b->m_42A = 0;
                    func_8002E548(b);
                }
            } else {
                b->m_42A = 0;
            }
        } else if (b->m_29C > 0) {
            Vector3 *p = &b->m_254;
            Vector3 *v = &b->m_2A0;
            int d = func_80099C20(p, v, 17);
            Vector3 *q = &b->m_260;

            if (func_80099C20(q, v, 17) < d) {
                VecCopyL(&n, p);
            } else {
                VecCopyL(&n, q);
            }
            if (func_8002D1EC(b, v, n)) {
                func_8002E548(b);
            }
        }
    }
    VecCopyL(&b->m_FC, &b->m_3B8);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_14", func_8002D870);
#endif

void func_8002E548(Bike *b) {
    Vector3 *v;

    b->m_2A0.vx = DeadZone14(b->m_2A0.vx);
    b->m_2A0.vy = DeadZone14(b->m_2A0.vy);
    b->m_2A0.vz = DeadZone14(b->m_2A0.vz);
    v = &b->m_2A0;
    b->m_29C = func_8009923C(v) >> 5;
    if ((b->m_5C8->m_10 || b->m_5CC->m_10) && b->m_118 < b->m_29C) {
        b->m_29C = b->m_118;
        func_80023140(v, abs(b->m_118 << 5), 24);
    }
    if (b->m_29C) {
        b->m_324 = 0;
    } else {
        func_8002E7E4(b, 0);
        b->m_324 = 1;
        VecZero(&b->m_2A0);
    }
}

int func_8002E684(Bike *b, Motion *m) {
    Vector3 h, n;
    int d;

    if (!m) {
        if (b->m_324) {
            return b->m_328;
        }
        m = b->m_5CC;
    }
    if (!b->m_29C) {
        b->m_324 = 1;
        return 0;
    }
    h = b->m_33C;
    func_80099D48(&h, 14);
    if (m->m_10) {
        if (m->m_18) {
            VecCopyL(&n, &b->m_260);
        } else if (m->m_14) {
            VecCopyL(&n, &b->m_254);
        }
        func_80023004(&h, n);
        func_800990E8(&h, 12);
    }
    b->m_328 = d = func_80099C20(&b->m_2A0, &h, 12) >> 5;
    b->m_324 = 1;
    if (b->m_29C < abs(d)) {
        if (d < 0) {
            b->m_328 = -b->m_29C;
        } else {
            b->m_328 = b->m_29C;
        }
    }
    return b->m_328;
}

void func_8002E7E4(Bike *b, int v) {
    b->m_328 = v;
}

void func_8002E7EC(Bike *b) {
    VecCopyL(&b->m_354, &b->m_330);
    if ((u32)((u8)b->m_58 - 1) < 2 && b->m_CC) {
        func_80022D44(&b->m_354, 26, b->m_CC, 12);
    }
}

void func_8002E85C(Bike *b, Vector3 *a, Vector3 *c) {
    if ((u32)((u8)b->m_58 - 1) < 2) {
        Vector3 h, u, w;
        Vector3 *pw = &w;
        Vector3 *pu = &u;

        h = b->m_330;
        VecCopyL(a, &h);
        func_80022D20(pw, a);
        func_800997A4(pu, pw);
        func_800990E8(pu, 26);
        func_80099B60(pw, pu, a, 26);
        VecCopyL(c, &w);
        func_800990E8(c, 26);
    } else {
        VecCopyL(a, &b->m_33C);
        VecCopyL(c, &b->m_348);
    }
}

/* The value at p brought towards 0 by k, scaled by how far the heading's
 * side is from the vector between 0x254 and 0x260 (their dot product);
 * past 0 it stops there. Each new value is stored and tested in one
 * statement (`t = *p = ...`), as the original keeps it in one register. */
void func_8002E984(Bike *b, int *p, int k) {
    Vector3 a, d;
    int dot, v, t;

    a.vy = 0;
    a.vx = b->m_330.vz;
    a.vz = -b->m_330.vx;
    func_80099898(&d, &b->m_254, &b->m_260);
    func_80098F94(&d, 12);
    dot = func_80099C20(&a, &d, 26);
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

/* The bike's velocity (0x2A0) stepped: the force at 0x2F4 added (scaled
 * by the motor's value at 0x148 and the mass at 0x298). In the air only
 * the speed is brought down by the drag at 0x308; on the ground the
 * velocity is split along the two ground axes (func_8002E85C) and the
 * normal, each part brought towards 0 by the drag at 0x300/0x308 and
 * capped, the grip at 0x3AC turning some of each part along the others,
 * and the parts added back together. Then the change from the last step
 * (0x2AC) along the heading gives 0x0F4. `pt` only for the final sum: as
 * a pointer set before the two additions it takes $s0, and `&s` $s1, as
 * the original's. */
void func_8002EBC0(Bike *b) {
    Vector3 f, a, c, pa, pc, n, pn, t, s;
    int dn;
    int k = b->m_motor->m_148 * 1000;
    int q = k / b->m_298;
    Vector3 *v;

    f.vx = func_80097A68(b->m_2F4.vx * b->m_298, 17, k);
    f.vy = (b->m_2F4.vy << 14) / q * 8;
    f.vz = func_80097A68(b->m_2F4.vz * b->m_298, 17, k);
    v = &b->m_2A0;
    func_800997D0((long *)v, (long *)&f);
    if (!b->m_5CC->m_10) {
        func_8002E548(b);
        f.vz = (b->m_300.vz << 12) / q;
        if (b->m_29C > 0) {
            b->m_29C -= f.vz;
            if (b->m_29C < 0) {
                b->m_29C = 0;
            }
        } else if (b->m_29C < 0) {
            b->m_29C += f.vz;
            if (b->m_29C > 0) {
                b->m_29C = 0;
            }
        }
        func_80023140(v, abs(b->m_29C << 5), 24);
    } else {
        int da, dc, on;
        Vector3 *pt;

        VecZero(&a);
        VecZero(&c);
        func_8002E85C(b, &a, &c);
        da = func_80099C20(v, &a, 26);
        pa = a;
        func_800994F0(&pa, da, 26);
        dc = func_80099C20(v, &c, 26);
        pc = c;
        func_800994F0(&pc, dc, 26);
        func_80099B60(&n, &c, &a, 26);
        dn = func_80099C20(v, &n, 26);
        pn = n;
        func_800994F0(&pn, dn, 26);
        f.vx = func_80097A68(b->m_300.vx, 17, q);
        f.vy = 0;
        f.vz = func_80097A68(b->m_300.vz, 17, q);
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
        if (b->m_5CC->m_14 && b->m_5CC->m_18) {
            if (b->m_2B8 << 5 < da) {
                da = b->m_2B8 << 5;
            }
            if (b->m_118 << 5 < dn) {
                dn = b->m_118 << 5;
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
        func_800994F0(&pa, da, 26);
        on = 0;
        if (!b->m_40D && (b->m_58 != 1 || b->m_29C <= 0xA000)) {
            on = 1;
        }
        if (b->m_29C > 0x1000) {
            on = 1;
        }
        if (on && b->m_3AC) {
            int m = MULSHIFT(da, b->m_3AC, 16);

            if (m) {
                t = n;
                func_800994F0(&t, m, 26);
                func_800997D0((long *)&pa, (long *)&t);
                func_80023140(&pa, abs(da), 26);
            }
        }
        VecCopyL(&pn, &n);
        func_800994F0(&pn, dn, 26);
        if ((b->m_motor->m_20 & 8 || b->m_58 == 1) && on && b->m_3AC && abs(b->m_440) < 0x851) {
            int m = MULSHIFT(dn, b->m_3AC, 16);

            if (m) {
                func_800997A4(&t, &a);
                func_800994F0(&t, m, 26);
                func_800997D0((long *)&pn, (long *)&t);
                func_80023140(&pn, abs(dn), 26);
            }
        }
        pt = &t;
        func_80099898(&s, &pa, &pn);
        func_80099898(pt, &s, &pc);
        VecCopyL(&b->m_2A0, &t);
    }
    func_8002E548(b);
    func_800998D0(&a, v, &b->m_2AC);
    c = b->m_330;
    func_80099D48(&c, 14);
    b->m_F4 = func_80099C20(&c, &a, 17);
    b->m_F4 = (b->m_F4 << 12) / b->m_290;
    VecCopyL(&b->m_2AC, &b->m_2A0);
}

void func_8002F328(Bike *b) {
    if (b->m_5CC->m_10) {
        int f = b->m_F4;
        int o = f;
        int p;
        short h;

        if (!b->m_58 && !b->m_5CC->m_14 && f < 0) {
            f /= 2;
        }
        if (f > 0x64000) {
            f = 0x64000;
        }
        if (f < -0x64000) {
            f = -0x64000;
        }
        if (!b->m_14F && b->m_29C > 0x1000 && b->m_2DF && o < b->m_motor->m_48 &&
            D_800C5E14->m_378->m_10->m_state != 7) {
            f += b->m_motor->m_48;
        }
        h = b->m_motor->m_14A / 2;
        p = f * b->m_motor->m_148;
        if (!b->m_58) {
            if (b->m_14F) {
                h /= 2;
            }
        } else if (b->m_3F7) {
            p /= 3;
        }
        b->m_30C.vx -= MULSHIFT(p, h, 24);
    }
}
