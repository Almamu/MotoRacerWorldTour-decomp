#include "common.h"
#include "match.h"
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

int func_80025614(Bike *b, int front, int back, Vector3 n0, Vector3 n1, Vector3 p0, Vector3 p1,
                  int k);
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
Vector3 *func_80099D48(Vector3 *v, int shift);         // v >> shift
Vector3 *func_800995C4(Vector3 *v, int a);             // v * a, 4.12
int func_80097A68(int x, int sh, int n);               // (x << sh) / n
int func_8009923C(Vector3 *v);                         // its length
Vector3 *func_80099D74(Vector3 *v, int shift);         // v << shift
Vector3 *func_80099690(Vector3 *v, int k);             // v / k
Vector3 *func_800996D4(Vector3 *d, int k, Vector3 *s); // d = k * s
// d = s / k (returns d; declared void as this file saw it)
void func_8009975C(Vector3 *d, Vector3 *s, int k);
// func_800998D0 (a - b) as this file's original saw it: returning nothing
void func_800998D0_void(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("func_800998D0");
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

/* The bike on the ground (chunk_38's contacts): n0/n1 the normals and p0/p1
 * the points of the front and back contacts (each there if front/back),
 * k the bounce. With both, the one nearer the wheel's place in time is
 * kept (returns 1). The speed along the normal is taken off the velocity
 * (and the owner falls, m_187 -3, on a hard landing: k 0xCCC), the speed
 * clamped (to 0x2000 and the top speed, less on a long jump), the wheels'
 * points pushed out of the ground, their middle into m_5D0, the turn
 * stepped (func_80026164), and 0x5C the landing's strength. */
int func_80025614(Bike *b, int front, int back, Vector3 n0, Vector3 n1, Vector3 p0, Vector3 p1,
                  int k) {
    Vector3 n;
    Vector3 a;
    Vector3 v;
    Vector3 d;
    Vector3 e;
    Vector3 f;
    Vector3 g;
    Vector3 h;
    Vector3 i;
    Vector3 j;
    int r = 0;
    u32 behind;
    Vector3 *hd;
    Vector3 *vel;
    int speed;
    int dn;
    int push;
    int l;
    int o;

    func_80099D48(&n0, 14);
    func_80099D48(&n1, 14);
    hd = &b->m_330;
    vel = &b->m_2A0;
    behind = (u32)func_80099C20(hd, vel, 26) >> 31;
    speed = b->m_29C;
    if (speed && front && back) {
        int l0;

        VecCopyL(&a, &b->m_3C4);
        VecCopyL(&v, &p0);
        func_80099D48(&a, 5);
        func_800998D0_void(&d, &v, &a);
        l0 = func_80097A68(func_8009923C(&d), 12, speed);
        VecCopyL(&a, &b->m_3D0);
        VecCopyL(&v, &p1);
        func_80099D48(&a, 5);
        func_800998D0_void(&e, &v, &a);
        VecCopyL(&d, &e);
        if (func_80097A68(func_8009923C(&d), 12, speed) < l0) {
            front = 0;
        } else {
            back = 0;
        }
        r = 1;
    }
    if (front) {
        VecCopyL(&n, &n0);
    } else if (back) {
        VecCopyL(&n, &n1);
    }
    a = b->m_360;
    func_80099D48(&a, 14);
    dn = func_80099C20(&a, &n, 12);
    if ((u32)b->m_E8 > 2000) {
        if (b->m_58) {
            int t = func_80099C20(hd, &n, 26) < -0xCCC;

            if (b->m_2E0 || (t && b->m_118 / 2 < speed)) {
                goto fall;
            }
            if (b->m_58 == 1 && b->m_5CC->m_10 && -func_80099C20(vel, &n, 17) > b->m_118 / 3) {
                b->m_54->m_187 = -1;
            }
        } else if (b->m_2E0 || (dn < -0x999 && b->m_118 / 3 < speed) ||
                   b->m_118 * 8 / 10 < b->m_29C) {
        fall:
            k = 0xCCC;
            b->m_54->m_187 = -3;
        }
    }
    {
        int sp = b->m_29C;
        int s, t, lim;

        if (!b->m_5CC->m_10) {
            k = 0x199;
        } else if (b->m_58 == 2) {
            k = 0x51;
        }
        if (dn > 0) {
            dn = 0;
        }
        s = k * dn / 4096;
        t = s * sp / 4096;
        lim = 0x2000;
        if (!b->m_58) {
            lim = 0x800;
        }
        if (sp && -lim < t) {
            s = (-lim << 12) / sp;
        }
        d = n;
        func_800995C4(&d, s + dn);
    }
    if (func_8002E684(b, 0) < 0) {
        func_800998D0_void(&f, &a, &d);
        VecCopyL(&v, &f);
        func_800995C4(&v, b->m_29C);
    } else if (dn < -0xFEB) {
        Vector3 *pf = &f;

        func_800996D4(&g, -b->m_29C, &a);
        func_8009975C(pf, &g, 0x1000);
        VecCopyL(&v, &f);
        func_80099690(&v, 3);
    } else {
        func_800998D0_void(&f, &a, &d);
        VecCopyL(&v, &f);
        if (func_8009923C(&v) > 0x1000) {
            func_80098F94(&v, 12);
        }
        func_800995C4(&v, b->m_29C);
    }
    l = func_8009923C(&v);
    o = l;
    if (b->m_5CC->m_10) {
        int lim;

        if (!b->m_58) {
            lim = 0x11000;
        } else if (b->m_58 == 1) {
            lim = 0xA000;
        } else {
            lim = 0x4000;
        }
        if (l > lim && (u32)b->m_EC > 1000) {
            if (b->m_58 == 1) {
                l = l / 3;
            } else {
                l = l * 2 / 3;
            }
            if (l < lim) {
                l = lim;
            }
        }
    }
    if (l < 0x2000) {
        l = 0x2000;
    } else if (l > b->m_118) {
        l = b->m_118;
    }
    if (o != l) {
        func_80098F94(&v, 12);
        func_800995C4(&v, l);
    }
    b->m_29C = l;
    VecCopyL(&b->m_2A0, &v);
    func_80099D74(vel, 5);
    push = 0;
    if (front) {
        VecCopyL(&f, &b->m_3C4);
        VecCopyL(&h, &p0);
    } else if (back) {
        VecCopyL(&f, &b->m_3D0);
        VecCopyL(&h, &p1);
    }
    func_80099D48(&f, 5);
    if (speed) {
        func_800998D0_void(&i, &h, &f);
        push = b->m_290 - func_80097A68(func_8009923C(&i), 12, speed);
    }
    if (front) {
        VecCopyL(&b->m_234, &p0);
        func_80099D74(&b->m_234, 5);
    } else if (back) {
        VecCopyL(&b->m_240, &p1);
        func_80099D74(&b->m_240, 5);
    }
    f = b->m_330;
    func_80099D48(&f, 9);
    func_800995C4(&f, b->m_motor->m_14C);
    if (push <= 0) {
        if (front) {
            func_800998D0_void(&g, &b->m_234, &f);
            VecCopyL(&b->m_240, &g);
            func_80099898(&h, &b->m_234, &b->m_240);
            func_8009975C(&g, &h, 2);
            VecCopyL(&b->m_5D0->m_04, &g);
        } else if (back) {
            func_80099898(&g, &b->m_240, &f);
            VecCopyL(&b->m_234, &g);
            func_80099898(&h, &b->m_234, &b->m_240);
            func_8009975C(&g, &h, 2);
            VecCopyL(&b->m_5D0->m_04, &g);
        }
    } else {
        VecCopyL(&g, &v);
        func_80099D74(&g, 5);
        func_800995C4(&g, push);
        if (front) {
            func_800997D0((long *)&b->m_234, (long *)&g);
            func_800998D0_void(&h, &b->m_234, &f);
            VecCopyL(&b->m_240, &h);
            func_80099898(&j, &b->m_234, &b->m_240);
            func_8009975C(&h, &j, 2);
            VecCopyL(&b->m_5D0->m_04, &h);
        } else if (back) {
            func_800997D0((long *)&b->m_240, (long *)&g);
            func_80099898(&h, &b->m_240, &f);
            VecCopyL(&b->m_234, &h);
            func_80099898(&i, &b->m_234, &b->m_240);
            func_8009975C(&h, &i, 2);
            VecCopyL(&b->m_5D0->m_04, &h);
        }
    }
    if (b->m_F8) {
        b->m_404 = 0;
        b->m_394 += b->m_F8 * 16;
        b->m_F8 = 0;
    }
    func_80026164(b, &n, (front && !behind) || (back && behind));
    b->m_EC = 0;
    func_80026648(b, (Placed *)b->m_5D0);
    VecCopyL(&b->m_3DC, &b->m_234);
    VecCopyL(&b->m_3E8, &b->m_240);
    b->m_5B = 1;
    {
        int c = MULSHIFT(dn, speed, 12) * -255 / 40960;

        if (c > 255) {
            c = 255;
        }
        b->m_5C = c;
    }
    return r;
}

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

/* Steps the timers at 0xEC and 0xF0 and spends the impulse left in m_F2
 * (by the rate at 0x290 per frame) into m_394 and m_3AC. f0 and f2 are
 * unsigned: the original reads the fields again with lhu for them. */
void func_80026364(Bike *b) {
    int d = 0;
    unsigned short f0 = b->m_F0;

    b->m_EC += b->m_298;
    if (b->m_F0 > 0) {
        unsigned short f2 = b->m_F2;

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
        if ((short)f0 > 0) {
            b->m_F0 = f0 - b->m_298;
            if (b->m_F0 <= 0) {
                b->m_F0 = 0;
            }
        }
    }
    b->m_3AC += d;
}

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
    func_800998D0_void(&w, &p->m_pos, &v);
    VecCopy(&b->m_240, &w);
    func_80099898(&w, &p->m_pos, &v);
    VecCopy(&b->m_234, &w);
}

int func_80026720(Bike *b) {
    return func_8002357C(b->m_motor, func_8002675C(b, b->m_2BC), b->m_gear);
}

/* The clamp (docs/matching/issue-11-langimg-chunk10.md): its outer test
 * on r and its inner one on a copy (s), so all three arms go into one
 * temporary and the kept value isn't stored before the test (GCC's
 * "A op B ? A : C" shortcut); OPAQUE(r) keeps the temporary's copy back
 * into r, which GCSE would otherwise propagate into the minimum (one
 * instruction short); the square read from the field twice. */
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
            int s = r;
            int m;

            r = r < 0 ? 0 : s <= 0x1000 ? r : 0x1000;
            OPAQUE(r); // keeps the copy back from the clamp's temporary
            m = r < x ? r : x;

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
        int k;

        if (!b->m_58) {
            k = b->m_428 * b->m_428 / 4096;
        } else {
            k = b->m_428;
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

int func_800269C4(Bike *b, int x) {
    return func_800236F0(b->m_motor, x, b->m_gear);
}

int func_800269F0(Bike *b, int x) {
    return func_80023788(b->m_motor, x, b->m_gear);
}

/* The engagement's unsigned copy is taken in the first test ((u = b->m_28E, ...)), which gives the
 * original's two loads in their registers; the first clamp is int compared as shorts, cross-jumped
 * into the last as in the original. */
/* The clutch's engagement (m_28E, 4.12): rising towards the engine's
 * speed, held at 0.2 on the ground at a standstill, or set from the
 * engine speed's ratio to m_2BE when shifting; clamped to 0 to 1. */
void func_80026A1C(Bike *b) {
    int e = func_800269C4(b, b->m_E4);
    u16 u;

    if (b->m_28C != 0x1000 && (u = b->m_28E, b->m_28E < 0x1000)) {
        if (b->m_2BC < e) {
            int v = u + b->m_290 * 5;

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
            b->m_28E = u + b->m_290;
            if (b->m_28E > 0x333) {
                b->m_28E = 0x333;
            }
        }
        return;
    }
    if (b->m_clutch == 2 || (!b->m_149 && (b->m_2BC <= b->m_motor->m_26 || e < b->m_motor->m_26))) {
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

/* The address m + 0x6C is its own instruction (not folded into the load) only when taken in the
 * test, after m_28C's (rp = m->m_ratio, c > 0). */
/* The engine speed's step: the torque (func_8002675C) over the engine's
 * inertia (more through the clutch and the gear), less a drag when free
 * in the air, by the clutch's slip (m_290); capped on the ground while the
 * wheel turns slower, then added to m_2BC by at most 1 a frame, caught up
 * with the wheel's when engaged, and kept in the motor's range. */
void func_80026BCC(Bike *b) {
    Motor *m = b->m_motor;
    int c = b->m_28E;
    int in = m->m_30;
    int *rp;
    short lo;
    short hi;
    int a;
    int e;
    int d;

    if (c > 0) {
        in += MULSHIFT(MULSHIFT(m->m_44, (m->m_08 << 12) / m->m_ratio[b->m_gear], 12), c, 12);
    }
    if (b->m_5CC->m_18 && b->m_28C > 0 && (rp = m->m_ratio, c > 0)) {
        int r;

        /* the byte offset in d, which lives on to the clamp below: a pseudo for
         * global alloc, so rp gets $v0 and the offset $v1 as the original */
        d = b->m_gear << 2;
        r = *(int *)((u8 *)rp + d);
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

/* The steering asked for, clamped to the top speed (0x118). */
static inline void Steer10(Bike *b) {
    int v = func_8002E684(b, 0);
    int max = b->m_118;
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

/* The clutch's states: 1 (engaged: the steering again, when 0x28E is
 * full), 3 and 4 (the gear change done: the shift added to the gear), 2
 * (the shift dropped). The steering is an inline called from both
 * branches: the original has the call's arguments set in each, merged
 * from the jal on. */
void func_80026FA0(Bike *b) {
    int st = b->m_clutch;
    int e;

    if (st == 1) {
        b->m_clutch = 0;
        e = b->m_28E;
        if (e != 0x1000) {
            return;
        }
        if (b->m_28C >= 0x1000) {
            goto done;
        }
        b->m_28C = e;
        Steer10(b);
    } else if ((u32)(st - 3) < 2) {
        b->m_gear += b->m_shift;
        b->m_shift = 0;
        b->m_clutch = 1;
        b->m_2D0 = 0;
        b->m_28E = 0x1000;
        b->m_28C = 0x1000;
        Steer10(b);
    } else {
        goto other;
    }
done:
    func_800271E0(b);
    return;
other:
    if (st == 2 && b->m_shift) {
        b->m_shift = 0;
    }
}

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

/* The engine speed from the speed asked for, clamped to the motor's range;
 * m_2BE follows it down. */
void func_800271E0(Bike *b) {
    b->m_2BC = func_800269C4(b, b->m_E4);
    if (b->m_2BC < b->m_motor->m_26) {
        b->m_2BC = b->m_motor->m_26;
    }
    if (b->m_2BC > 0x1000) {
        b->m_2BC = 0x1000;
    }
    if (b->m_2BE > b->m_2BC) {
        b->m_2BE = b->m_2BC;
    }
}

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
