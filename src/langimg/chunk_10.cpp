#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-11-langimg-chunk10.md). */

extern "C" {
// Something placed: its position at 4
struct Placed {
    int m_00;
    Vector3 m_pos;
};

void func_80026364(Bike *b);
void func_80026450(Bike *b, SVECTOR *v);
void func_800264B0(Bike *b);
void func_8002659C(Bike *b);
void func_80026648(Bike *b, Placed *p);
int func_80026720(Bike *b);
int func_8002675C(Bike *b, int x);
int func_800269C4(Bike *b, int x);
int func_800269F0(Bike *b, int x);
void func_80026A1C(Bike *b);
void func_80026FA0(Bike *b);
void func_8002726C(Bike *b, short *ratio);
void func_80026BCC(Bike *b);
int func_80027098(Bike *b);
int func_800270FC(Bike *b);
int func_800271BC(Bike *b);
void func_800271D0(Bike *b);
void func_800271E0(Bike *b);
int func_8002E684(Bike *b, int a);
void func_80026164(Bike *b, Vector3 *dir, int turn);
void func_80098F94(Vector3 *v, int shift);
void func_800990E8(Vector3 *v, int shift);
int func_80099C20(Vector3 *a, Vector3 *b, int shift);
int func_80022FA4(Vector3 *a, Vector3 *b, int s);
void func_8002E548(Bike *b);
void func_800630D8(Bike *b);
Vector3 *func_80099D48(Vector3 *v, int shift); // v >> shift
Vector3 *func_800995C4(Vector3 *v, int a);     // v * a, 4.12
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

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_10", func_80025614);

/* A turn starts: the heading kept, and with a turn, its side (towards dir,
 * or across the bike's m_2A0) and size (at least 400) in m_F2, for 1000. */
void func_80026164(Bike *b, Vector3 *dir, int turn) {
    Vector3 v;

    if (b->m_58 == 1) {
        v = b->m_2A0;
        func_80098F94(&v, 26);
        VecCopy(&b->m_360, &v);
    }
    if (b->m_58 || !dir) {
        VecCopyL(&b->m_45C, &b->m_330);
        b->m_45C.vy = 0;
        func_800990E8(&b->m_45C, 26);
        b->m_468 = 0;
        b->m_470 = 0x1000;
    }
    b->m_46C = 0;
    if (turn) {
        int s;

        if (dir) {
            VecCopy(&v, dir);
        } else {
            v.vy = 0;
            v.vx = -b->m_2A0.vz;
            v.vz = b->m_2A0.vx;
            func_800990E8(&v, 12);
        }
        s = func_80099C20(&b->m_330, &v, 26);
        if (IABS(s) < 400) {
            if (s > 0) {
                s = 400;
            } else {
                s = -400;
            }
        }
        if (dir && func_80022FA4(&b->m_330, &b->m_2A0, 26) > 0) {
            s = -s;
        }
        if (IABS(b->m_F2) < IABS(s)) {
            b->m_F2 = s;
        }
        b->m_F0 = 1000;
    }
    b->m_324 = 0;
    b->m_E4 = func_8002E684(b, 0);
    b->m_28C = 0x1000;
    if (b->m_28E == 0x1000) {
        func_800271E0(b);
    }
}

#ifdef NON_MATCHING
/* A first draft: the original moves b to $a2 and keeps m_F0 and m_F2 in
 * registers as both shorts and u16s; registers and layout differ (59 off) */
void func_80026364(Bike *b) {
    int d = 0;
    short f0;

    b->m_EC += b->m_298;
    f0 = b->m_F0;
    if (b->m_F0 > 0) {
        short f2 = b->m_F2;

        if (b->m_F2) {
            int r = (b->m_290 << 13) / 4096;

            if (b->m_F2 > 0) {
                if (r < b->m_F2) {
                    d = r << 4;
                    b->m_F2 = f2 - r;
                    b->m_394 += d;
                } else {
                    d = b->m_F2 << 4;
                    b->m_F2 = 0;
                    b->m_394 += d;
                }
            } else if (b->m_F2 < 0) {
                r = -r;
                if (b->m_F2 < r) {
                    d = r << 4;
                    b->m_F2 = f2 - r;
                    b->m_394 += d;
                } else {
                    d = b->m_F2 << 4;
                    b->m_F2 = 0;
                    b->m_394 += d;
                }
            }
        }
        if (f0 > 0) {
            b->m_F0 = f0 - b->m_298;
            if (b->m_F0 <= 0) {
                b->m_F0 = 0;
            }
        }
    }
    b->m_3AC += d;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_10", func_80026364);
#endif

void func_80026450(Bike *b, SVECTOR *v) {
    b->m_54->m_188 = 1;
    b->m_3F5 = 1;
    b->m_2E0 = 0;
    SVecZero(&b->m_54->m_304);
    if (v) {
        b->m_54->m_304 = *v;
    }
    b->m_E8 = 0;
    b->m_43E = 0;
}

void func_800264B0(Bike *b) {
    int v, w;

    if (b->m_2E4 >= 0x334) {
        b->m_2E4 -= 0x20;
        if (b->m_2E4 < 0x333) {
            b->m_2E4 = 0x333;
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

void func_8002659C(Bike *b) {
    b->m_E8 = 0;
    func_80024584(b);
    func_8002E548(b);
    b->m_2BC = b->m_motor->m_26;
    b->m_gear = 0;
    b->m_clutch = 2;
    b->m_F0 = 0;
    b->m_F2 = 0;
    b->m_3F4 = 1;
    b->m_3F5 = 0;
    b->m_110 = 0;
    b->m_F4 = 0;
    func_800630D8(b);
    b->m_40C = 1;
    b->m_2C0 = 0;
    b->m_2F0 = 0x1000;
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
void func_80026648(Bike *b, Placed *p) {
    Vector3 v, w;

    v = b->m_330;
    func_80099D48(&v, 9);
    func_800995C4(&v, b->m_motor->m_14E);
    func_800998D0(&w, &p->m_pos, &v);
    VecCopy(&b->m_240, &w);
    func_80099898(&w, &p->m_pos, &v);
    VecCopy(&b->m_234, &w);
}

int func_80026720(Bike *b) {
    return func_8002357C(b->m_motor, func_8002675C(b, b->m_2BC), b->m_gear);
}

#ifdef NON_MATCHING
/* Registers and one copy (127 off, 153 instructions for 154): the original copies the clamped ratio ($a0) into the division result's register ($v1) before the min, which none of a ternary, an if, a statement expression or a separate variable gave; and m_2F0 is in $a1 (the original's $a3), so the shift constant takes $a3 for $t0 and everything after it its neighbour */
/* The motor's torque at engine speed x, scaled: by the clutch (m_2F0,
 * 4.12; above 1 it eases off towards 1 with the speed), by 1.2 for some
 * motors when m_554 is negative, by 1.05 unless m_3F6, by m_428 (squared
 * for the first motor kind), by 1/8 when m_2E8, and when D_800D5FD4's bit
 * 2 is set by the engine speed (0.75 of the range and up: 3). */
int func_8002675C(Bike *b, int x) {
    int t = func_800235F8(b->m_motor, x);
    int c = b->m_2F0;

    if (c != 0x1000) {
        int f;

        if (c > 0x1000) {
            int r = b->m_29C / (b->m_118 / 4096);
            int k = r < 0 ? 0 : r > 0x1000 ? 0x1000 : r;
            int m = k < x ? k : x;

            f = MULSHIFT(c - 0x1000, 0x1000 - m, 12) + 0x1000;
        } else {
            f = c;
        }
        t = MULSHIFT(t, f, 12);
    }
    if (b->m_58 && b->m_5CC->m_10 && b->m_554 < 0) {
        t = t * 120 / 100;
    }
    if (!b->m_3F6) {
        t = t * 105 / 100;
    }
    if (b->m_428 < 0x1000) {
        int k = b->m_428;

        if (!b->m_58) {
            k = k * k / 4096;
        }
        t = MULSHIFT(t, k, 12);
    }
    if (b->m_2E8) {
        t /= 8;
    }
    if (D_800D5FD4 & 4) {
        t = MULSHIFT(t, x < 0xC00 ? x * 4 : 0x3000, 12);
    }
    return t;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_10", func_8002675C);
#endif

int func_800269C4(Bike *b, int x) {
    return func_800236F0(b->m_motor, x, b->m_gear);
}

int func_800269F0(Bike *b, int x) {
    return func_80023788(b->m_motor, x, b->m_gear);
}

#ifdef NON_MATCHING
/* The first clamp, written as int compared as shorts, is now cross-jumped into the last one as in the original; the middle chain inside a do-while (the permuter's find: it moves the call result into $a0); left: the two loads of 0x28E in each other's registers (7 off) */
/* The clutch's engagement (m_28E, 4.12): rising towards the engine's
 * speed, held at 0.2 on the ground at a standstill, or set from the
 * engine speed's ratio to m_2BE when shifting; clamped to 0 to 1. */
void func_80026A1C(Bike *b) {
    int e = func_800269C4(b, b->m_E4);

    if (b->m_28C != 0x1000 && b->m_28E < 0x1000) {
        if (b->m_2BC < e) {
            int v = b->m_28E + b->m_290 * 5;

            b->m_28E = v;
            if ((short)v >= 0) {
                if ((short)v > 0x1000) {
                    v = 0x1000;
                }
            } else {
                v = 0;
            }
            b->m_28E = v;
            return;
        }
        if (b->m_149 && b->m_28E < 0x333) {
            b->m_28E += b->m_290;
            if (b->m_28E > 0x333) {
                b->m_28E = 0x333;
            }
        }
        return;
    }
    do {
        if (b->m_clutch == 2 ||
            (!b->m_149 && (b->m_2BC <= b->m_motor->m_26 || e < b->m_motor->m_26))) {
            b->m_28E = 0;
        } else if (e < b->m_2BE) {
            b->m_28E = (e << 12) / b->m_2BE;
            if (b->m_149 && b->m_28E < 0x800) {
                b->m_28E = 0x800;
            }
        } else {
            b->m_28E = 0x1000;
            b->m_2BE = b->m_motor->m_26;
        }
    } while (0);
    {
        u16 v = b->m_28E;

        if (b->m_28E >= 0) {
            if (b->m_28E > 0x1000) {
                v = 0x1000;
            }
        } else {
            v = 0;
        }
        b->m_28E = v;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_10", func_80026A1C);
#endif

#ifdef NON_MATCHING
/* Nine off: the second inertia term reads the gear ratio through m + 0x6C formed first (in the last test's delay slot) and the gear's offset added to it; GCC folds 0x6C into the load whatever the form (a pointer, an inline, pointer arithmetic, a cast), and m_28C takes $v1 for $a2 */
/* The engine speed's step: the torque (func_8002675C) over the engine's
 * inertia (more through the clutch and the gear), less a drag when free
 * in the air, by the clutch's slip (m_290); capped on the ground while the
 * wheel turns slower, then added to m_2BC by at most 1 a frame, caught up
 * with the wheel's when engaged, and kept in the motor's range. */
void func_80026BCC(Bike *b) {
    Motor *m = b->m_motor;
    int c = b->m_28E;
    int in = m->m_30;
    short lo;
    short hi;
    int a;
    int e;
    int d;

    if (c > 0) {
        in += MULSHIFT(MULSHIFT(m->m_44, (m->m_08 << 12) / m->m_ratio[b->m_gear], 12), c, 12);
    }
    if (b->m_5CC->m_18 && b->m_28C > 0 && c > 0) {
        int r = m->m_ratio[b->m_gear];
        int q;
        int d2;

        r = MULSHIFT(r, r, 12);
        q = (m->m_0C << 12) / r;
        d2 = MULSHIFT(c * b->m_28C / 4096, q, 12);
        in += d2;
    }
    lo = m->m_26;
    hi = 0x1000;
    a = func_8002675C(b, b->m_2BC) / in;
    if (!b->m_2E2 && !b->m_149) {
        int drag = b->m_2BC * b->m_2BC / 4096 + 0x100;

        a -= drag;
    }
    in = a * b->m_290;
    e = func_800269C4(b, func_8002E684(b, 0));
    if (b->m_149 && e < b->m_2BE && b->m_motor->m_26 < b->m_2BE) {
        int q = MULSHIFT(in, 0x1000000 / b->m_290, 12);

        if (b->m_28E < 0x1000) {
            if (q > 0x3C000) {
                in = b->m_290 * 60;
            }
        } else if (b->m_28C < 0x1000) {
            if (q > 0xA000) {
                in = b->m_290 * 10;
            }
        }
    }
    in = MULSHIFT(in, 0x98C9EB0 / b->m_motor->m_34, 12);
    in /= 4096;
    if (in < -0x1000) {
        d = -0x1000;
    } else if (in <= 0x1000) {
        d = in;
    } else {
        d = 0x1000;
    }
    b->m_2BC += d;
    if (b->m_2BC + 0x7A < e && b->m_28E == 0x1000 && b->m_28C < 0x1000) {
        b->m_2BC = e;
    }
    {
        u16 x = b->m_2BC;

        b->m_2BC = b->m_2BC < lo ? lo : hi < b->m_2BC ? hi : x;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_10", func_80026BCC);
#endif

#ifdef NON_MATCHING
/* A first draft: GCC here puts state 2 before states 3-4, and loads the
 * constants in other registers (56 off) */
void func_80026FA0(Bike *b) {
    int st = b->m_clutch;

    if (st == 1) {
        b->m_clutch = 0;
        if (b->m_28E != 0x1000) {
            return;
        }
        if (b->m_28C >= 0x1000) {
            goto done;
        }
        b->m_28C = b->m_28E;
    } else if ((u32)(st - 3) < 2) {
        b->m_gear += b->m_shift;
        b->m_shift = 0;
        b->m_clutch = 1;
        b->m_2D0 = 0;
        b->m_28E = 0x1000;
        b->m_28C = 0x1000;
    } else {
        if (st == 2 && b->m_shift) {
            b->m_shift = 0;
        }
        return;
    }
    {
        int v = func_8002E684(b, 0);
        int max = b->m_118;

        b->m_E4 = v;
        if (v < -max) {
            v = -max;
        } else if (v <= max) {
        } else {
            v = max;
        }
        b->m_E4 = v;
    }
done:
    func_800271E0(b);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_10", func_80026FA0);
#endif

/* Up a gear, if there's one. */
int func_80027098(Bike *b) {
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
int func_800270FC(Bike *b) {
    int cur = b->m_gear + b->m_shift;

    if (cur > 0) {
        if (!b->m_3F6) {
            int g = cur - 1;

            if (func_800236F0(b->m_motor, func_8002E684(b, 0), g) >= 0x1000) {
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

int func_800271BC(Bike *b) {
    return b->m_clutch == 2;
}

void func_800271D0(Bike *b) {
    b->m_clutch = 1;
    b->m_2D0 = 0;
}

#ifdef NON_MATCHING
/* The original reads m_2BC twice, as a short and as a u16 (15 off) */
/* The engine speed from the speed asked for, clamped to the motor's range;
 * m_2BE follows it down. */
void func_800271E0(Bike *b) {
    short e;

    b->m_2BC = func_800269C4(b, b->m_E4);
    if (b->m_2BC < b->m_motor->m_26) {
        b->m_2BC = b->m_motor->m_26;
    }
    e = b->m_2BC;
    if (b->m_2BC > 0x1000) {
        b->m_2BC = 0x1000;
        e = 0x1000;
    }
    if (e < b->m_2BE) {
        b->m_2BE = e;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_10", func_800271E0);
#endif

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
 * wheel (func_8002E684), clamped to the top engine speed either way. */
void func_8002726C(Bike *b, short *ratio) {
    int prev = b->m_2C0;

    b->m_2E3 = 0;
    if (b->m_149 && !b->m_2DC) {
        b->m_2EC = 0;
    }
    if (b->m_28E < 0x1000 && b->m_58 != 2) {
        Motor *m = b->m_motor;
        int f = ((b->m_2BE - m->m_26) << 12) / (0x1000 - m->m_26);

        if (f < 0x800) {
            f = f * 2 + 0x1000;
        } else {
            if (f > 0xC00) {
                int t = b->m_2EC += b->m_298;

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
            int v = MULSHIFT(b->m_2C0, f, 12);

            b->m_2C0 = v;
            if (prev < v) {
                prev = v;
            }
        }
    }
    if (!(D_800D5FD4 & 4)) {
        int cur = b->m_2C0;
        int lim = b->m_2C4;

        if (lim < cur) {
            Motor *m = b->m_motor;
            int top = lim + m->m_58;

            if (top >= cur) {
                b->m_2C0 = lim;
            } else {
                b->m_2C0 = lim - MULSHIFT(m->m_5C, cur - top, 12);
                if (b->m_2C0 < 1200) {
                    b->m_2C0 = 1200;
                }
                if (b->m_2C0 > b->m_2C4) {
                    b->m_2C0 = b->m_2C4;
                }
            }
        }
    }
    if (b->m_2C0 < prev) {
        if (prev) {
            *ratio = (b->m_2C0 << 12) / prev;
        }
        if (*ratio > 0x1000) {
            *ratio = 0x1000;
        }
        if (*ratio < 0) {
            *ratio = 0;
        }
        if (b->m_28E < 0x1000) {
            int e;
            int x;

            b->m_E4 += MULSHIFT((prev - b->m_2C0) * b->m_290, 0x1000000 / b->m_motor->m_44, 12);
            e = func_800269F0(b, 0x1000);
            x = b->m_E4;
            if (e < x) {
                b->m_E4 = e;
                x = e;
            }
            b->m_E4 = Clamp10(x, b->m_118);
        } else {
            b->m_E4 = func_800269F0(b, b->m_2BC);
        }
    } else {
        int e = func_8002E684(b, 0);

        b->m_E4 = e;
        b->m_E4 = Clamp10(e, b->m_118);
    }
}
