#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-14-langimg-chunk13.md). */

extern "C" {
// The ground's lookups (chunk_04)
struct Ground13 {
    void *m_00;
};
int func_8001B350(Ground13 *g, Vector3 *v);
int func_8001AFF4(void *g, Vector3 *v, Vector3 *n);
void func_8001B15C(void *g, Vector3 *v, Vector3 *out, Vector3 *n);
int func_80099C20(Vector3 *a, Vector3 *b, int shift); // a dot product
int func_8009931C(Vector3 *v);
int func_80097A68(int a, int shift, int b);
void func_80023140(Vector3 *v, int len, int shift);
int func_8006BBC4(AnimChan *c, int dt);
Vector3 *func_800995C4(Vector3 *v, int len);

int func_8002CED4(Bike *b, Vector3 *v, Vector3 n, int k, int f);
int func_8002B800(Bike *b, Ground13 *g, Vector3 *p, Vector3 *n, int y, int f);
int func_8002D1EC(Bike *b, Vector3 *v, Vector3 n);
void func_8002D3C0(Bike *b, int a, int c);
void func_8002B91C(Bike *b, Vector3 *p0, Vector3 *n0, Vector3 *p1, Vector3 *n1);
Vector3 *func_80099D48(Vector3 *v, int shift); // v >> shift
Vector3 *func_80099D74(Vector3 *v, int shift); // v << shift
void func_80098F94(Vector3 *v, int shift);     // normalized
void func_8009975C(Vector3 *d, Vector3 *s,
                   int k); // d = s / k (returns d; void as this file saw it)
Vector3 *func_800996D4(Vector3 *d, int k, Vector3 *s); // d = k * s
void func_800997A4(Vector3 *d, Vector3 *s); // d = -s (returns d; void as this file saw it)
int func_8009923C(Vector3 *v);              // its length
int func_80063A04(Bike *b);
int func_8002E684(Bike *b, Motion *m);
void func_8002E548(Bike *b);
void func_8002B40C(Bike *b, int front);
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

int func_8002B800(Bike *b, Ground13 *g, Vector3 *p, Vector3 *n, int y, int f) {
    Vector3 m, t;
    int r = 1;

    t = *p;
    if (func_8001B350(g, p) != -1) {
        VecCopyL(p, &t);
        p->vy = y;
        if (y < 0) {
            p->vy = 0;
        }
        SetVec13(&m, 0, 0x4000000, 0);
        r = 0;
    } else if (f) {
        p->vy = func_8001AFF4(g->m_00, p, &m);
    } else {
        func_8001B15C(g->m_00, p, p, &m);
    }
    VecCopyL(n, &m);
    return r;
}

#ifdef NON_MATCHING
/* 961 of 1390 instructions differ, 42 aligned (1189 off, 78 aligned before
 * group 1x's greedy sweep: the two vector helpers called as void, a do and
 * a split). */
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
void func_8002B91C(Bike *b, Vector3 *p0, Vector3 *n0, Vector3 *p1, Vector3 *n1) {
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
    func_80099D48(&nf, 14);
    nb = *n1;
    func_80099D48(&nb, 14);
    pf = *p0;
    func_80099D74(&pf, 5);
    pb = *p1;
    func_80099D74(&pb, 5);
    o254 = b->m_254;
    o260 = b->m_260;
    old24C = b->m_24C;
    old250 = b->m_250;
    if (nf.vy > 0) {
        VecCopyL(&b->m_254, &nf);
        b->m_24C = pf.vy;
    }
    if (nb.vy > 0) {
        VecCopyL(&b->m_260, &nb);
        b->m_250 = pb.vy;
    }
    b->m_416 = 0;
    b->m_424 = 0;
    if (b->m_24C + b->m_motor->m_B4 >= b->m_234.vy) {
        b->m_5D0->m_14 = 1;
    } else {
        b->m_5D0->m_14 = 0;
    }
    if (b->m_58 && b->m_58 != 3 && (b->m_149 || b->m_29C > 0x6000) && b->m_5D0->m_14) {
        int s, lim, a, sign, dt, y;
        Vector3 *pt;
        Vector3 *pi;
        Vector3 *pm;

        func_800998D0(&d, &b->m_234, &b->m_3C4);
        func_80099D48(&d, 5);
        e.vx = d.vz;
        e.vy = 0;
        e.vz = -d.vx;
        func_80098F94(&e, 12);
        s = func_80099C20(&e, &b->m_254, 12);
        lim = 0x555;
        if (b->m_58 == 1) {
            lim = 0x666;
        }
        a = s >= 0 ? s : -s;
        if (a > lim) {
            sign = 0;
            if (s < 0) {
                sign = -1;
            } else if (s > 0) {
                sign = 1;
            }
            if (b->m_58 == 1) {
                if (a < lim + 0x4CC) {
                    s = (a - lim) * (lim + 0x4CC) / 1228;
                    goto neg;
                }
            } else {
                s = ((a - lim) << 12) / (0x1000 - lim);
            neg:
                if (sign < 0) {
                    s = -(s >= 0 ? s : -s);
                }
            }
            VecCopyL(&h, &b->m_254);
            h.vy = 0;
            func_80098F94(&h, 12);
            func_800998D0(&t, &b->m_234, &b->m_3C4);
            VecCopyL(&d, &t);
            dt = func_80099C20(&d, &h, 12);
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
            func_800996D4(pi, (dt >= 0 ? dt : -dt) * (s >= 0 ? s : -s) / 4096, &h);
            func_8009975C(pt, pi, 0x1000);
            func_80099898(pi, &b->m_234, pt);
            VecCopyL(&b->m_234, &i);
            j = b->m_234;
            func_80099D48(&j, 5);
            if (func_8002B800(b, (Ground13 *)b->m_22C, &j, &k, b->m_24C, 1)) {
                VecCopyL(&nf, &k);
                func_80099D48(&nf, 14);
                VecCopyL(&b->m_254, &nf);
                VecCopyL(&pf, &j);
                func_80099D74(&pf, 5);
                b->m_24C = pf.vy;
                if (b->m_58 != 1) {
                    b->m_234.vy = pf.vy;
                }
            }
            y = b->m_5D0->m_04.vy;
            pm = &m;
            func_80099898(&l, &b->m_240, &b->m_234);
            func_8009975C(pm, &l, 2);
            VecCopyL(&b->m_5D0->m_04, &m);
            if (b->m_58 == 1) {
                b->m_5D0->m_04.vy = y;
            }
            b->m_416 = 1;
        }
    }
    {
        int f114;
        int f118;

        f114 = 0;
        f118 = 0;
        d = b->m_234;
        e = b->m_240;
        if (b->m_24C + b->m_motor->m_B4 >= b->m_234.vy) {
            b->m_5D0->m_14 = 1;
        } else {
            b->m_5D0->m_14 = 0;
        }
        if (b->m_250 + b->m_motor->m_B8 >= b->m_240.vy) {
            b->m_5D0->m_18 = 1;
        } else {
            b->m_5D0->m_18 = 0;
        }
        if (b->m_58 == 3) {
            fast = 0;
            gap = 0;
            st = b->m_29C * b->m_290 / 4096;
            st <<= 5;
            if (b->m_254.vy < 0xAAA) {
                int sp = func_8002E684(b, 0);

                if (sp > 0) {
                    int lo = b->m_234.vy;
                    int top = st * 4;

                    if (lo < old24C) {
                        lo = old24C;
                    }
                    gap = b->m_24C - lo;
                    if (b->m_2DE) {
                        top = st << 6;
                    }
                    if (b->m_254.vy < 0x555 && gap > 0x4000) {
                        f114 = 1;
                    } else if ((sp > 0x7FFF || !b->m_5D0->m_18) && (gap > 0x10000 || gap > top)) {
                        f114 = 1;
                    }
                }
            } else {
                int g = b->m_24C - b->m_234.vy;

                if (func_8002E684(b, 0) > 0x1000 && g > 0x10000 && st * 2 < g && !b->m_52C[3]) {
                    f114 = 1;
                    fast = 1;
                }
            }
            if (!f114) {
                if (gap > 0x10000) {
                    int lo = b->m_234.vy;

                    if (lo < old24C) {
                        lo = old24C;
                    }
                    b->m_24C = lo + 0x10000;
                }
            }
            if (f114) {
                if (b->m_5D0->m_18) {
                    Vector3 *pt = &t;
                    Vector3 *ph = &h;

                    b->m_24C = old24C;
                    VecCopyL(&b->m_234, &b->m_3C4);
                    VecCopyL(&b->m_3DC, &b->m_234);
                    b->m_5D0->m_04.vy += st;
                    func_800998D0(pt, &b->m_234, &b->m_5D0->m_04);
                    func_800998D0(ph, &b->m_5D0->m_04, pt);
                    VecCopyL(&b->m_240, &h);
                    b->m_30C.vx += st / 3;
                    func_800997A4(&t, &b->m_2A0);
                    func_8009975C(&h, &t, 2);
                    VecCopyL(&b->m_2A0, &h);
                    if (func_8002E684(b, 0) < 0x4000) {
                        func_800996D4(&h, -4, &b->m_330);
                        VecCopyL(&b->m_2A0, &h);
                        func_80099D48(&b->m_2A0, 9);
                    }
                } else {
                    int dd;

                    if (old24C < b->m_24C) {
                        b->m_24C = old24C;
                    }
                    if (fast || (dd = func_80099C20(&b->m_254, &b->m_2A0, 12)) > 0) {
                        b->m_2A0.vx = -b->m_2A0.vx / 2;
                        b->m_2A0.vz = -b->m_2A0.vz / 2;
                    } else {
                        /* &t and &i in registers of their own before the
                     * second call, &t in $s3: the bike's pointer then
                     * skips it */
                        Vector3 *pt;
                        Vector3 *pi;

                        h = b->m_254;
                        func_800995C4(&h, dd);
                        pt = &t;
                        pi = &i;
                        func_800996D4(&j, 3, &h);
                        func_8009975C(pi, &j, 2);
                        func_800998D0(pt, &b->m_2A0, pi);
                        VecCopyL(&b->m_2A0, &t);
                    }
                }
                func_8002E548(b);
                b->m_52C[2] = 0;
            }
            fast = 0;
            if (b->m_260.vy < 0x555) {
                int s0;

                h = b->m_330;
                h.vy = 0;
                t = b->m_2A0;
                t.vy = 0;
                s0 = func_80099C20(&b->m_260, &b->m_330, 26);
                if (func_80099C20(&h, &t, 26) < 0 && s0 > 0) {
                    f118 = 0;
                    if (b->m_250 - b->m_240.vy > 0x1000) {
                        f118 = 1;
                    }
                }
            } else {
                int g = b->m_250 - b->m_240.vy;

                if (func_8002E684(b, 0) < -0x1000 && g > 0x10000 && st * 2 < g && !b->m_52C[2]) {
                    f118 = 1;
                    fast = 1;
                }
            }
            if (f118 && !f114) {
                int dd;

                if (fast || (dd = func_80099C20(&b->m_260, &b->m_2A0, 12)) > 0) {
                    h.vx = -b->m_2A0.vx / 2;
                    h.vy = b->m_2A0.vy;
                    h.vz = -b->m_2A0.vz / 2;
                } else {
                    Vector3 *pi;
                    Vector3 *pj;

                    t = b->m_260;
                    func_800995C4(&t, dd);
                    pi = &i;
                    pj = &j;
                    func_800996D4(&k, 3, &t);
                    func_8009975C(pj, &k, 2);
                    func_800998D0(pi, &b->m_2A0, pj);
                    VecCopyL(&h, &i);
                }
                if (b->m_5D0->m_14) {
                    VecCopyL(&b->m_2A0, &h);
                    func_80023140(&b->m_2A0, 0x10000, 24);
                } else {
                    VecCopyL(&b->m_2A0, &h);
                }
                func_8002E548(b);
                if (b->m_29C < 0x800) {
                    func_80023140(&b->m_2A0, 0x10000, 24);
                    func_8002E548(b);
                }
            }
            if (b->m_254.vy < 0x400) {
                int s0 = func_80099C20(&b->m_254, &b->m_330, 26);
                int sp = func_8002E684(b, 0);

                if (s0 > 0 && (sp > 0 || b->m_52C[2])) {
                    if (b->m_5CC->m_10) {
                        b->m_52C[2] = 1;
                    }
                } else {
                    b->m_52C[2] = 0;
                }
            } else if (b->m_52C[2] && b->m_24C >= b->m_234.vy && b->m_24C - 0xAAAA < b->m_234.vy) {
                b->m_52C[2] = 0;
            }
            if (b->m_260.vy < 0x400) {
                if (func_80099C20(&b->m_260, &b->m_330, 26) < 0) {
                    int sp = func_8002E684(b, 0);

                    if (b->m_5CC->m_10 && sp < 0x1000 && sp >= -0x1FFF) {
                        b->m_52C[3] = 1;
                    }
                } else {
                    b->m_52C[3] = 0;
                }
            } else if (b->m_52C[3] && b->m_250 >= b->m_240.vy && b->m_250 - 0xAAAA < b->m_240.vy) {
                b->m_52C[3] = 0;
            }
            if (b->m_52C[2] && old24C < b->m_24C) {
                b->m_24C = old24C;
                VecCopyL(&b->m_254, &o254);
                if (func_8002E684(b, 0) > 0 && b->m_234.vy < b->m_240.vy) {
                    func_800998D0(&h, &b->m_3C4, &b->m_234);
                    h.vy = 0;
                    if (func_80099C20(&b->m_254, &h, 17) > 0) {
                        func_800997D0((long *)&b->m_234, (long *)&h);
                        func_800997D0((long *)&b->m_5CC->m_04, (long *)&h);
                        func_800997D0((long *)&b->m_240, (long *)&h);
                    }
                }
            }
            if (b->m_52C[3] && old250 < b->m_250) {
                b->m_250 = old250;
                VecCopyL(&b->m_260, &o260);
                if (b->m_240.vy < b->m_234.vy) {
                    func_800998D0(&h, &b->m_3D0, &b->m_240);
                    h.vy = 0;
                    if (func_80099C20(&b->m_260, &h, 17) > 0) {
                        func_800997D0((long *)&b->m_234, (long *)&h);
                        func_800997D0((long *)&b->m_5CC->m_04, (long *)&h);
                        func_800997D0((long *)&b->m_240, (long *)&h);
                    }
                }
            }
        }
        func_8002B40C(b, 1);
        moved = 0;
        {
            Motor *mo = b->m_motor;
            int y = b->m_24C;
            int g = b->m_234.vy;
            int top = mo->m_BC + y - mo->m_B4;

            if (top >= g) {
                b->m_234.vy = top;
                b->m_5D0->m_14 = 1;
                if (b->m_58) {
                    int mid = b->m_5D0->m_04.vy;
                    int o = b->m_240.vy;

                    do {
                        b->m_240.vy = mid - (b->m_234.vy - mid);
                    } while (0);
                    if (o < b->m_240.vy) {
                        b->m_240.vy = o;
                    } else {
                        moved = 1;
                    }
                }
            } else if (y + mo->m_B4 - mo->m_C0 >= g) {
                b->m_5D0->m_14 = 1;
            } else {
                b->m_5D0->m_14 = 0;
            }
        }
        if (b->m_250 + b->m_motor->m_B8 >= b->m_240.vy) {
            b->m_5D0->m_18 = 1;
        } else {
            b->m_5D0->m_18 = 0;
        }
        func_8002B40C(b, 0);
        {
            Motor *mo = b->m_motor;
            int y = b->m_250;
            int g = b->m_240.vy;
            int top = mo->m_C4;
            top += y;
            top -= mo->m_B8;

            if (top >= g) {
                b->m_240.vy = top;
                b->m_5D0->m_18 = 1;
                if (b->m_58) {
                    Motion *mm = b->m_5D0;

                    if (!mm->m_14) {
                        int up = b->m_2A0.vy > -0x20000;

                        if (!b->m_5C8->m_10 && b->m_430 > 200) {
                            up = 0;
                        }
                        if (b->m_14A) {
                            up = 0;
                        }
                        if (up) {
                            int dy = b->m_240.vy - e.vy;

                            if (dy > 0) {
                                mm->m_04.vy += dy;
                                b->m_234.vy += dy;
                            }
                        } else {
                            int o = b->m_234.vy;
                            int n = mm->m_04.vy + (mm->m_04.vy - b->m_240.vy);

                            b->m_234.vy = n;
                            if (o < n) {
                                b->m_234.vy = o;
                            } else {
                                Motor *m2 = b->m_motor;
                                int y2 = b->m_24C;
                                int t2 = m2->m_BC + y2 - m2->m_B4;

                                moved = 1;
                                if (t2 >= n) {
                                    b->m_234.vy = t2;
                                    mm->m_14 = 1;
                                } else if (y2 + m2->m_B4 - m2->m_C0 >= n) {
                                    mm->m_14 = 1;
                                } else {
                                    mm->m_14 = 0;
                                }
                            }
                        }
                    }
                }
            } else if (y + mo->m_B8 - mo->m_C8 >= g) {
                b->m_5D0->m_18 = 1;
            } else {
                b->m_5D0->m_18 = 0;
            }
        }
        if (!*(u16 *)b->m_52C) {
            if (b->m_58 == 3) {
                if (!f114) {
                    int dy = (b->m_240.vy + b->m_234.vy) / 2 - b->m_5D0->m_04.vy;

                    if (dy >= 0) {
                        b->m_5D0->m_04.vy += dy;
                    }
                }
            } else if (b->m_5D0->m_18 || b->m_5D0->m_14) {
                b->m_5D0->m_04.vy = (b->m_240.vy + b->m_234.vy) / 2;
            }
        } else if (b->m_52C[0] && b->m_5D0->m_14) {
            b->m_54->m_187 = -1;
            b->m_52C[0] = 0;
            b->m_52C[2] = 0;
            b->m_52C[3] = 0;
        } else if (b->m_52C[1] && b->m_5D0->m_18) {
            b->m_54->m_187 = -2;
            b->m_52C[1] = 0;
            b->m_52C[2] = 0;
            b->m_52C[3] = 0;
        }
        {
            int len;

            func_800998D0(&h, &b->m_234, &b->m_240);
            h.vy = b->m_24C - b->m_250;
            func_80099D48(&h, 5);
            len = func_8009923C(&h);
            if (len > 0 && (b->m_5D0->m_18 || b->m_5D0->m_14)) {
                b->m_154 = -(((b->m_24C - b->m_250) >> 5 << 12) / len);
            } else {
                b->m_154 = 0;
            }
        }
        if (b->m_254.vy < b->m_260.vy) {
            VecCopyL(&b->m_3B8, &b->m_254);
        } else {
            VecCopyL(&b->m_3B8, &b->m_260);
        }
        if (b->m_58 && moved) {
            int a;

            func_800998D0(&i, &b->m_234, &b->m_240);
            VecCopyL(&t, &i);
            func_80098F94(&t, 17);
            t.vy >>= 5;
            a = -t.vy;
            {
                int v = a < -0xE66 ? -0xE66 : a > 0xE66 ? 0xE66 : a;

                b->m_3B0 = v;
            }
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_13", func_8002B91C);
#endif

int func_8002CED4(Bike *b, Vector3 *v, Vector3 n, int k, int f) {
    int r;
    int dot = func_80099C20(v, &n, 12);

    r = 0;
    if (dot < 0) {
        int len = func_8009931C(v);
        int h = 0;
        int y, d;
        int lim, kind, div;

        if (n.vy) {
            h = -func_80097A68(MULSHIFT(v->vx, n.vx, 12) + MULSHIFT(v->vz, n.vz, 12), 12, n.vy);
        }
        y = v->vy;
        d = h - y;
        if (D_800C5E14->m_378->m_10->m_state == 6) {
            if (d > 0x10000) {
                d -= 0x10000;
            } else {
                d = 0;
            }
            if (b->m_434 >= 200) {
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
                int g = b->m_motor->m_185[b->m_motor->m_170].m_01[0];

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
                l = func_8009931C(v);
                big = l ? (f || l > len + 0x2000) : 0;
                if (big) {
                    func_80023140(v, len, 24);
                    if (b->m_29C > 0x5000) {
                        int t = d >> 5;

                        t = 0x1000 - t / b->m_motor->m_168;

                        if (t < 0xC00) {
                            t = 0xC00;
                        }
                        {
                            int vy = v->vy;

                            func_800995C4(v, t);
                            v->vy = vy;
                        }
                    }
                }
            }
        }
    }
    return r;
}

int func_8002D1EC(Bike *b, Vector3 *v, Vector3 n) {
    int r = 0;
    int len, d;

    if (func_80099C20(v, &n, 17)) {
        len = func_8009931C(v);
        d = 0;
        if (n.vy) {
            d = -func_80097A68(MULSHIFT(v->vx, n.vx, 12) + MULSHIFT(v->vz, n.vz, 12), 12, n.vy);
        }
        d -= v->vy;
        if (b->m_14F) {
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
            if (func_8009931C(v) > 0x20000) {
                func_80023140(v, len, 25);
            }
            r = 1;
        }
    }
    return r;
}

// The rate's old value saved before the rate is computed: with the store in
// between, the channel's value is read again after its test, as the original.
void func_8002D3C0(Bike *b, int a, int c) {
    if (b->m_58) {
        int old, on, s;
        u8 k;

        b->m_534.m_08 = 0x428;
        b->m_534.m_0C = 0x249;
        on = (b->m_5CC->m_00 & 0x200) != 0;
        old = b->m_534.m_00;
        if (on && c && a < 63) {
            on = 0;
        }
        k = b->m_58;
        if ((u32)(k - 1) < 2 && b->m_14A) {
            if (b->m_254.vy < 0xF80 || b->m_260.vy < 0xF80) {
                b->m_415 = 1;
            }
            if ((s8)k == 1 && b->m_29C <= 0xEFFF) {
                b->m_415 = 0;
            }
        }
        if (b->m_415) {
            on = 1;
        }
        if (b->m_5CC->m_10) {
            if (on && (!b->m_550 || (b->m_550 == 2 && b->m_554 > 0 && b->m_554 - b->m_55C < 0))) {
                b->m_550 = 1;
            }
            if (b->m_550 == 1) {
                if (on) {
                    if (b->m_415 && b->m_29C <= 0x7FFF) {
                        b->m_550 = 3;
                        b->m_415 = 0;
                    } else {
                        b->m_534.m_0C = 0x400;
                        b->m_534.m_08 = 0x451;
                        b->m_534.m_04 = 0;
                        func_8006BBC4(&b->m_534, b->m_298);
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
                func_8006BBC4(&b->m_534, b->m_298);
            } else if (b->m_550 == 2) {
                b->m_534.m_0C = 0x400;
                b->m_534.m_08 = 0x451;
                b->m_534.m_04 = 0x1000;
                func_8006BBC4(&b->m_534, b->m_298);
            }
        } else {
            b->m_534.m_0C = 0x400;
            b->m_534.m_08 = 0x451;
            b->m_550 = 2;
            b->m_534.m_04 = 0x1000;
            func_8006BBC4(&b->m_534, b->m_298);
        }
        if ((u32)(b->m_550 - 2) < 2 && b->m_534.m_00 > 0xFE0) {
            b->m_534.m_00 = 0x1000;
            b->m_550 = 0;
        }
        b->m_55C = b->m_554;
        s = ((b->m_534.m_00 - old) << 12) / b->m_290;
        b->m_554 = s;
        if (b->m_5CC->m_10) {
            b->m_410 = 0;
            if (!b->m_5D0->m_10) {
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
