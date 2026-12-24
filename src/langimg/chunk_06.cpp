#include "common.h"
#include "langimg/race.h"
#include "langimg/ui.h"
#include "langimg/particle.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/bike.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-7-langimg-chunk06.md). */

extern "C" {
// A span of a triangle for func_8001EAF4: its height and first row, which
// half, and the racer's values it needs
struct Span06 {
    int m_h;
    int m_04[4];
    int m_z;
    int m_up;
    int m_nx;
    int m_nz;
    int m_d;
    int m_k;
    int m_138;
    int m_cx;
    int m_cz;
    int m_158;
    int m_154;
    int m_15C;
    int m_count;
};

// A sphere: a position and a radius
struct Sphere {
    Vector3 m_pos;
    int m_radius;
};

extern int D_800D6100;           // the frame's time
extern ParticleDef D_800C4994[]; // the particles' kinds
extern short D_800CA968[256];    // random 4.12 fractions
extern u16 D_800C4D14;           // the next of them
int func_8009923C(Vector3 *v);
void func_80098E9C(Vector3 *v);
Vector3 *func_800994F0(Vector3 *v, int a, int shift); // v * a >> shift
void func_8001F13C(Particles *ps, int kind, Vector3 *to, Vector3 *from, Vector3 *vel, int strength);
Vector3 *func_80099574(Vector3 *v, int drag); // returns v
void func_8001DFD8(Racer *r, int dist);
void func_8001F67C(Particles *p);

extern int D_800CA7D0; // the static racer's users
extern int D_800CA7D8; // a Racer, declared small so its address is one la
extern Camera *D_800C8864;
extern int D_800D5F38;
void func_8001DA44(Racer *r, MATRIX *m);
int func_8009707C(RacePlane *plane, Vector3 *v);
void func_8001E240(Racer *r, int a, int b, int c, int *d, int *e, int *f);
int func_8001E458(Racer *r, int a, int b, int c, int *pa, int *pb, int *pc, Vector3 *tris, int n);
void func_8001EAF4(Racer *r, int *xa, int sa, int *xb, int sb, struct Span06 *s);
void func_8001D99C(Racer *r);
void func_8001D760(Racer *r, int n0, int n1, int a, int b, int c, int d, int e, int f, int g,
                   int h);
void func_8001D23C(Racer *r, int a, int b, int c, int d);
void func_80096E7C(RacePlane *p); // its constructor
extern short D_800BF3A0[][2];     // sines and cosines by angle (4.12)
void func_8001DA10(Racer *r);
int func_8001DF10(Racer *r, Vector3 *v, int lo, int hi, int *depth);
void func_8001E110(Racer *r);
int func_8001E118(Racer *r, Vector3 *p, int radius);
void func_8001E1C8(Racer *r, Sphere *s, int n, u8 *out, int stride);
void func_8001F090(void);
void func_8001F0CC(void);
void func_8001F10C(Particles *p);
}

static inline void VecSet(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* A racer set up: its ranges and arrays, three planes on its own normals,
 * its frame from the angle m_150. */
void func_8001D760(Racer *r, int n0, int n1, int a, int b, int c, int d, int e, int f, int g,
                   int h) {
    RacePlane *p, *q;
    int i, j;

    r->m_168 = a << 12;
    r->m_164 = e;
    r->m_158 = c;
    r->m_17C = c;
    r->m_154 = b - e;
    r->m_178 = b;
    r->m_174 = (d << 12) / 360;
    func_8001D23C(r, a << 12, r->m_174, 0x800, 0);
    r->m_16C = r->m_144;
    func_8001D99C(r);
    r->m_08 = n0;
    r->m_0C = n1;
    if (n0) {
        r->m_00 = new int[n0];
    }
    if (r->m_0C) {
        r->m_04 = new int[r->m_0C];
    }
    r->m_1C = f;
    r->m_20 = g;
    r->m_24 = h;
    func_8001DA10(r);
    q = p = new RacePlane[3];
    i = 2;
    do {
        func_80096E7C(q);
        q++;
    } while (--i != -1);
    r->m_B8 = p;
    for (j = 0; j < 3; j++) {
        r->m_B8[j].m_n = &r->m_94[j];
    }
    VecSet(&r->m_34, -D_800BF3A0[r->m_150 & 0xFFF][1] << 14, 0,
           -D_800BF3A0[r->m_150 & 0xFFF][0] << 14);
    VecSet(&r->m_40, 0, 0, -0x4000000);
    VecSet(&r->m_4C, D_800BF3A0[r->m_150 & 0xFFF][1] << 14, 0,
           -D_800BF3A0[r->m_150 & 0xFFF][0] << 14);
    VecSet(&r->m_70, 0, 0, 0);
    VecSet(&r->m_7C, 0, 0, 0);
    VecSet(&r->m_88, 0, 0, 0);
}

/* The racer's arrays freed. */
void func_8001D99C(Racer *r) {
    if (r->m_00) {
        delete[] r->m_00;
        r->m_00 = 0;
    }
    if (r->m_04) {
        delete[] r->m_04;
        r->m_04 = 0;
    }
    if (r->m_B8) {
        delete[] r->m_B8;
        r->m_B8 = 0;
    }
}

void func_8001DA10(Racer *r) {
    if (r->m_08) {
        memset(r->m_00, 0, r->m_08 * 4);
    }
}

/* The racer placed by a matrix: its side axes from its slot's angle, its
 * planes' normals and distances, and its outline's ten points, each
 * rotated, then moved by the translation. */
void func_8001DA44(Racer *r, MATRIX *m) {
    Vector3 p;
    Vector3 a, b, c, d, e, f, g, h, t, k;
    volatile int u; // never used: its 4 bytes come before the spill slot, as in the original
    RacePlane *pl;
    int i;
    int w, s, x;

    if (r->m_180) {
        int j = (r->m_180->m_38 / 2) & 0xFFF;

        VecSet(&r->m_58, 0, -D_800BF3A0[j][1] << 14, -D_800BF3A0[j][0] << 14);
        VecSet(&r->m_64, 0, D_800BF3A0[j][1] << 14, -D_800BF3A0[j][0] << 14);
    }
    GTE_SET_RT_V(m);
    pl = r->m_B8;
    for (i = 0; i < 3; i++, pl++) {
        Vector3 *pp = &p;

        func_8009887C((long *)(&r->m_34 + i), (long *)pl->m_n);
        func_8009887C((long *)(&r->m_70 + i), (long *)pp);
        func_800997D0((long *)pp, m->t);
        pl->m_d = -(MULSHIFT(pl->m_n->vx, p.vx, 26) + MULSHIFT(pl->m_n->vy, p.vy, 26) +
                    MULSHIFT(pl->m_n->vz, p.vz, 26));
    }
    r->m_138 = (r->m_164 << 13) / D_800BF3A0[r->m_150 & 0xFFF][0];
    VecSet(&t, 0, 0, -r->m_138 << 12);
    w = s = r->m_164 * 4096;
    if (D_800C5E14 && !(D_800C5E14->m_378->m_00 & 0xA8) && D_800D5F38 != 0x10 && D_800D5F38 != 8) {
        w = s + (s >> 1);
    }
    c.vy = d.vy = b.vy = a.vy = 0;
    e.vx = -s;
    f.vx = s;
    e.vy = f.vy = 0;
    e.vz = f.vz = -w;
    k.vx = k.vy = 0;
    k.vz = s;
    b.vx = r->m_148 + s;
    a.vx = -b.vx;
    b.vz = a.vz = r->m_15C / 2;
    c.vx = -r->m_148 / 2 - s;
    d.vx = -c.vx;
    c.vz = d.vz = r->m_15C;
    h.vx = r->m_14C + s / 4 * 5;
    g.vx = -h.vx;
    h.vy = g.vy = 0;
    h.vz = g.vz = r->m_158 * 3 << 10;
    func_8009887C((long *)&t, (long *)&r->m_C0);
    func_800997D0((long *)&r->m_C0, m->t);
    func_8009887C((long *)&a, (long *)&r->m_pts[0]);
    func_800997D0((long *)&r->m_pts[0], m->t);
    func_8009887C((long *)&b, (long *)&r->m_pts[1]);
    func_800997D0((long *)&r->m_pts[1], m->t);
    func_8009887C((long *)&c, (long *)&r->m_pts[2]);
    func_800997D0((long *)&r->m_pts[2], m->t);
    func_8009887C((long *)&d, (long *)&r->m_pts[3]);
    func_800997D0((long *)&r->m_pts[3], m->t);
    func_8009887C((long *)&e, (long *)&r->m_pts[4]);
    func_800997D0((long *)&r->m_pts[4], m->t);
    func_8009887C((long *)&f, (long *)&r->m_pts[5]);
    func_800997D0((long *)&r->m_pts[5], m->t);
    func_8009887C((long *)&k, (long *)&r->m_pts[6]);
    func_800997D0((long *)&r->m_pts[6], m->t);
    func_8009887C((long *)&g, (long *)&r->m_pts[7]);
    func_800997D0((long *)&r->m_pts[7], m->t);
    func_8009887C((long *)&h, (long *)&r->m_pts[8]);
    func_800997D0((long *)&r->m_pts[8], m->t);
}

/* Whether v is inside the racer's three planes; its depth past the
 * second. */
int func_8001DF10(Racer *r, Vector3 *v, int lo, int hi, int *depth) {
    int ok = 1;
    int i;

    for (i = 0; i < 3; i++) {
        int d = func_8009707C(&r->m_B8[i], v);

        if (lo < d) {
            ok = 0;
            break;
        }
        if (i == 1) {
            *depth = -d;
            if (hi < -d) {
                ok = 0;
                break;
            }
        }
    }
    return ok;
}

/* The racer's distance (or its own), and its planes' normals as the
 * light matrix. */
void func_8001DFD8(Racer *r, int dist) {
    MATRIX m;

    r->m_13C = 1;
    r->m_140 = dist ? dist >> 8 : r->m_15C >> 8;
    m.m[0][0] = r->m_B8[0].m_n->vx >> 14;
    m.m[0][1] = r->m_B8[0].m_n->vy >> 14;
    m.m[0][2] = r->m_B8[0].m_n->vz >> 14;
    m.m[1][0] = r->m_B8[1].m_n->vx >> 14;
    m.m[1][1] = r->m_B8[1].m_n->vy >> 14;
    m.m[1][2] = r->m_B8[1].m_n->vz >> 14;
    m.m[2][0] = r->m_B8[2].m_n->vx >> 14;
    m.m[2][1] = r->m_B8[2].m_n->vy >> 14;
    m.m[2][2] = r->m_B8[2].m_n->vz >> 14;
    GTE_SET_LIGHT_M(&m);
}

void func_8001E110(Racer *r) {
    r->m_13C = 0;
}

/* Whether a sphere is in front of the camera, in the light matrix's
 * frame. */
int func_8001E118(Racer *r, Vector3 *p, int radius) {
    int x = p->vx;
    int y = p->vy;
    int z = p->vz;
    int ok;

    x -= D_800C8864->m_pos.vx;
    y -= D_800C8864->m_pos.vy;
    z -= D_800C8864->m_pos.vz;
    x >>= 8;
    y >>= 8;
    z >>= 8;
    GTE_SET_IR(x, y, z);
    GTE_MVMVA_LIR();
    GTE_GET_MAC(x, y, z);
    radius >>= 8;
    ok = x < radius && y < radius && z < radius;
    if (r->m_140 >= 0) {
        int v = 0;

        if (ok) {
            v = -y < r->m_140 + radius;
        }
        ok = v;
    }
    return ok;
}

/* func_8001E118 for n spheres, stride bytes apart. */
void func_8001E1C8(Racer *r, Sphere *s, int n, u8 *out, int stride) {
    for (; n; n--) {
        *out++ = func_8001E118(r, &s->m_pos, s->m_radius);
        s = (Sphere *)((u8 *)s + stride);
    }
}

/* The racer's outline as six triangles on the ground, scaled down by
 * m_164, handed to func_8001E458 with the other arguments. */
void func_8001E240(Racer *r, int a, int b, int c, int *d, int *e, int *f) {
    Vector3 t[6][3];
    int i = 18;

    while (i--) {
    }
    t[0][0].vx = r->m_pts[4].vx / r->m_164;
    t[0][0].vz = r->m_pts[4].vz / r->m_164;
    t[0][1].vx = r->m_pts[8].vx / r->m_164;
    t[0][1].vz = r->m_pts[8].vz / r->m_164;
    t[0][2].vx = r->m_pts[5].vx / r->m_164;
    t[0][2].vz = r->m_pts[5].vz / r->m_164;
    t[1][0].vx = r->m_pts[4].vx / r->m_164;
    t[1][0].vz = r->m_pts[4].vz / r->m_164;
    t[1][1].vx = r->m_pts[7].vx / r->m_164;
    t[1][1].vz = r->m_pts[7].vz / r->m_164;
    t[1][2].vx = r->m_pts[8].vx / r->m_164;
    t[1][2].vz = r->m_pts[8].vz / r->m_164;
    t[2][0].vx = r->m_pts[1].vx / r->m_164;
    t[2][0].vz = r->m_pts[1].vz / r->m_164;
    t[2][1].vx = r->m_pts[8].vx / r->m_164;
    t[2][1].vz = r->m_pts[8].vz / r->m_164;
    t[2][2].vx = r->m_pts[7].vx / r->m_164;
    t[2][2].vz = r->m_pts[7].vz / r->m_164;
    t[3][0].vx = r->m_pts[1].vx / r->m_164;
    t[3][0].vz = r->m_pts[1].vz / r->m_164;
    t[3][1].vx = r->m_pts[7].vx / r->m_164;
    t[3][1].vz = r->m_pts[7].vz / r->m_164;
    t[3][2].vx = r->m_pts[0].vx / r->m_164;
    t[3][2].vz = r->m_pts[0].vz / r->m_164;
    t[4][0].vx = r->m_pts[1].vx / r->m_164;
    t[4][0].vz = r->m_pts[1].vz / r->m_164;
    t[4][1].vx = r->m_pts[0].vx / r->m_164;
    t[4][1].vz = r->m_pts[0].vz / r->m_164;
    t[4][2].vx = r->m_pts[2].vx / r->m_164;
    t[4][2].vz = r->m_pts[2].vz / r->m_164;
    t[5][0].vx = r->m_pts[1].vx / r->m_164;
    t[5][0].vz = r->m_pts[1].vz / r->m_164;
    t[5][1].vx = r->m_pts[2].vx / r->m_164;
    t[5][1].vz = r->m_pts[2].vz / r->m_164;
    t[5][2].vx = r->m_pts[3].vx / r->m_164;
    t[5][2].vz = r->m_pts[3].vz / r->m_164;
    func_8001E458(r, a, b, c, d, e, f, &t[0][0], 6);
}

/* zmax declared before the vertices, the cut's z0 - zmax in its own local
 * and the do-while (a macro's, likely) came from the permuter and sweeps;
 * the far half's cut is its own local (d) too
 * (docs/matching/issue-7-langimg-chunk06.md). */
/* The racer's ground triangles walked: each one's vertices turned so the
 * first is the farthest (z), cut at the racer's last row, its two halves
 * handed to func_8001EAF4 with their edges' slopes (16.12, x per z); what
 * that adds to the racer's counts at 0x28 to 0x30 is added (in quarters)
 * to *pa, *pb and *pc, and their sum returned. */
int func_8001E458(Racer *r, int a, int b, int c, int *pa, int *pb, int *pc, Vector3 *tris, int n) {
    Span06 s;
    int xa, xb;
    int zmax;
    int x0, z0, x1, z1, x2, z2;
    int sa, sb;
    int h, z;
    int c0, c1, c2;
    int ret;

    r->m_28 = a;
    r->m_2C = b;
    r->m_30 = c;
    zmax = (r->m_24 - 1) << 12;
    *pa = 0;
    *pb = 0;
    *pc = 0;
    s.m_nx = r->m_B8[1].m_n->vx >> 14;
    s.m_nz = r->m_B8[1].m_n->vz >> 14;
    s.m_d = r->m_B8[1].m_d;
    s.m_k = r->m_164 * s.m_nx;
    s.m_138 = r->m_138;
    s.m_cx = r->m_C0.vx;
    s.m_cz = r->m_C0.vz;
    s.m_158 = r->m_158;
    s.m_154 = r->m_154;
    s.m_15C = r->m_15C >> 12;
    s.m_count = 2;
    do {
        x0 = tris->vx;
        z0 = tris->vz;
        tris++;
        x1 = tris->vx;
        z1 = tris->vz;
        tris++;
        x2 = tris->vx;
        z2 = tris->vz;
        tris++;
        c0 = r->m_28;
        c1 = r->m_2C;
        c2 = r->m_30;
        while (z0 < z1 || z0 < z2) {
            int tx = x0;
            int tz = z0;

            x0 = x1;
            x1 = x2;
            x2 = tx;
            z0 = z1;
            z1 = z2;
            z2 = tz;
        }
        // one more reference to z2, so that z0 (its priority otherwise the
        // higher by a hair) takes the original's $s3 and z2 $s2
        __asm__("" : : "r"(z2));
        if (z1 >= z2) {
            if (z2 < z0 && zmax >= z2) {
                sa = ((x2 - x0) << 6) / (z2 - z0) << 6;
                xa = x0;
                h = z1 - z0;
                if (h < 0 && zmax >= z1) {
                    if (h >= -0xFFF) {
                        sb = 0;
                    } else {
                        sb = ((x1 - x0) << 6) / h << 6;
                    }
                    z = z0;
                    xb = x0;
                    if (zmax < z) {
                        z = zmax - z;
                        if (h < -0x1000) {
                            xa += MULSHIFT(sa, z, 12);
                            xb += MULSHIFT(sb, z, 12);
                        }
                        h -= z;
                        z = zmax;
                    }
                    if (z1 < 0) {
                        h -= z1;
                    }
                    s.m_h = h;
                    s.m_z = z;
                    s.m_up = 1;
                    func_8001EAF4(r, &xa, sa, &xb, sb, &s);
                }
                h = z2 - z1;
                if (h < 0) {
                    if (h >= -0xFFF) {
                        sb = 0;
                    } else {
                        sb = ((x2 - x1) << 6) / h << 6;
                    }
                    z = z1;
                    xb = x1;
                    if (zmax < z) {
                        z = zmax - z;
                        do {
                            int d0 = zmax - z0;

                            if (h < -0x1000) {
                                xa = x0 + MULSHIFT(sa, d0, 12);
                            }
                        } while (0);
                        xb = x1 + MULSHIFT(sb, z, 12);
                        h -= z;
                        z = zmax;
                    }
                    if (z2 < 0) {
                        h -= z2;
                    }
                    s.m_h = h;
                    s.m_z = z;
                    s.m_up = 0;
                    func_8001EAF4(r, &xa, sa, &xb, sb, &s);
                }
            }
        } else if (z1 < z0 && zmax >= z1) {
            sb = ((x1 - x0) << 6) / (z1 - z0) << 6;
            h = z2 - z0;
            xb = x0;
            if (h < 0 && zmax >= z2) {
                if (h >= -0x7FF) {
                    sa = 0;
                } else {
                    sa = ((x2 - x0) << 6) / h << 6;
                }
                z = z0;
                xa = x0;
                if (zmax < z) {
                    int d = zmax - z;

                    if (h < -0x800) {
                        xa += MULSHIFT(sa, d, 12);
                        xb += MULSHIFT(sb, d, 12);
                    }
                    h -= d;
                    z = zmax;
                }
                if (z2 < 0) {
                    h -= z2;
                }
                s.m_h = h;
                s.m_z = z;
                s.m_up = 1;
                func_8001EAF4(r, &xa, sa, &xb, sb, &s);
            }
            h = z1 - z2;
            if (h < 0) {
                if (h >= -0x7FF) {
                    sa = 0;
                } else {
                    sa = ((x1 - x2) << 6) / h << 6;
                }
                z = z2;
                xa = x2;
                if (zmax < z) {
                    int d0 = z0 - zmax;

                    z -= zmax;
                    if (h < -0x800) {
                        xa = x2 - MULSHIFT(sa, z, 12);
                        xb = x0 - MULSHIFT(sb, d0, 12);
                    }
                    h -= z;
                    z = zmax;
                }
                if (z1 < 0) {
                    h -= z1;
                }
                s.m_h = h;
                s.m_z = z;
                s.m_up = 0;
                func_8001EAF4(r, &xa, sa, &xb, sb, &s);
            }
        }
        *pa += (r->m_28 - c0) >> 2;
        *pb += (r->m_2C - c1) >> 2;
        *pc += (r->m_30 - c2) >> 2;
        ret = *pa + *pb + *pc;
        if (s.m_count) {
            s.m_count--;
        }
    } while (--n);
    return ret;
}

#ifdef NON_MATCHING
/* 284 of 359 instructions differ, 21 aligned (59 off, 45 aligned before group 1x's greedy sweep), the frame and shape right but for the
 * walk's start (docs/matching/issue-7-langimg-chunk06.md). The walk's
 * cell index is its own int after the cursor (so r->m_30, the second
 * half-slope and the width take 0x34 to 0x3C), the columns are divided in
 * place and the row inside the index. Left: the original copies the first
 * column into the walk's count before its start (`addu $a3, $a2`), and
 * computes the row first, into $a1; registers follow from there. The walk
 * is written with gotos in the original's block order. */
/* A triangle half's rows walked (func_8001E458): each row's span of
 * columns, xa to xb widened by half a slope each way and clipped to the
 * racer's width, looked up in the row's run-length table (runs of cells,
 * gaps negative), and each cell in it not flagged yet (0x8000 at 8)
 * flagged and listed at r->m_28 (s->m_count set) or r->m_2C. xa and xb are
 * stepped by their slopes a row at a time, the last step a fraction when
 * the half ends mid-row (s->m_up). */
// A ground cell (12 bytes): its position, and a flag (0x8000) once listed
struct Cell06 {
    short m_x;
    short m_z;
    u8 m_04[4];
    short m_flags;
    short m_0A;
};

// A row of cells: its runs (filled when positive, empty when negative),
// how many, and its first cell's index
struct Row06 {
    u8 m_00;
    u8 m_n;
    u8 m_02[4];
    u16 m_base;
    s8 *m_runs;
};

// Where a walk of a row's runs is
struct Cursor06 {
    u8 m_00;
    u8 m_n;
    u8 m_i;
    u8 m_left;
    u8 m_04;
    s8 m_run;
    u16 m_base;
    s8 *m_runs;
    s8 *m_p;
};

void func_8001EAF4(Racer *r, int *pxa, int sa, int *pxb, int sb, Span06 *s) {
    u8 buf[0x20];
    Cursor06 c;
    int idx;
    int xa, xb;
    int ha, hb;
    int w;
    Cell06 **la, **lb;
    int m30;
    Cell06 *cells;

    ha = sa / 2;
    xa = *pxa;
    xb = *pxb;
    la = (Cell06 **)r->m_28;
    lb = (Cell06 **)r->m_2C;
    w = r->m_20 << 12;
    cells = *(Cell06 **)(*(u8 **)((u8 *)D_800C5E14 + 0xC70) + 0x24);
    c.m_runs = (s8 *)buf;
    m30 = r->m_30;
    if (ha <= -0x2000 || ha >= 0x2000) {
        ha = 0;
    }
    hb = sb / 2;
    if (hb <= -0x2000 || hb >= 0x2000) {
        hb = 0;
    }
    if (s->m_h < 0) {
        do {
            if (s->m_z / 4096 >= 0) {
                int x0 = xa;
                int x1;

                if (ha != 0) {
                    int t = xa - ha;

                    if (t < xa) {
                        x0 = t;
                    }
                }
                if (x0 < w) {
                    if (x0 < 0) {
                        x0 = 0;
                    }
                    x1 = xb;
                    if (hb != 0) {
                        int t = xb - hb;

                        if (xb < t) {
                            x1 = t;
                        }
                    }
                    x1 += 0x1000;
                    if (x1 >= 0) {
                        Row06 **rp;
                        int n;
                        Cell06 *cell;

                        if (x1 >= w) {
                            x1 = w;
                        }
                        x0 /= 4096;
                        x1 /= 4096;
                        rp = &((Row06 **)r->m_1C)[s->m_z / 4096];
                        n = x1 - x0;
                        if (*rp != 0) {
                            int skip;
                            int filled = 0;
                            int off = -0x100;
                            int left = 0;
                            int seen = 0;
                            int i = 1;
                            int nr;
                            int *pidx = &idx;
                            s8 *p;
                            int run;
                            int start;
                            int k;
                            u8 nx;

                            skip = x0;
                            start = skip;
                            c.m_n = (*rp)->m_n;
                            c.m_base = (*rp)->m_base;
                            c.m_runs = (*rp)->m_runs;
                            idx = 0;
                            p = c.m_runs;
                            nr = c.m_n;
                            do {
                                run = *p++;
                            } while (0);
                            if (run >= 0) {
                                goto pos;
                            }
                            run = -run;
                            if (skip >= run) {
                                goto consume;
                            }
                            if (i == nr) {
                                goto done;
                            }
                        gap:
                            *pidx = c.m_base + filled;
                            off = start - seen - run;
                            left = *p - 1;
                            goto done;
                        pos:
                            if (skip < run) {
                                goto hit;
                            }
                            filled += run;
                        consume:
                            skip -= run;
                            seen += run;
                            if (i >= nr) {
                                goto done;
                            }
                            run = *p++;
                            i++;
                            if (run >= 0) {
                                goto pos;
                            }
                            run = -run;
                            if (skip >= run) {
                                goto consume;
                            }
                            if (i != nr) {
                                goto gap;
                            }
                        done:
                            nx = *(u8 *)p;
                            k = off;
                            c.m_p = p;
                            c.m_i = i;
                            c.m_left = left;
                            c.m_run = nx;
                            if (k >= 0) {
                                cell = &cells[idx];
                                goto sel;
                            }
                            goto chk;
                        hit:
                            p--;
                            i--;
                            off = run - skip - 1;
                            left = off;
                            *pidx = c.m_base + filled + skip;
                            goto done;
                        chk:
                            if (idx != -1) {
                                cell = &cells[idx];
                            } else {
                                cell = 0;
                            }
                        sel:
                            if (k >= 0) {
                                if (n < -off) {
                                    n = 0;
                                }
                                goto ok;
                            } else {
                                k = -off;
                                if (n >= k) {
                                    n -= k;
                                    goto ok;
                                }
                            }
                        }
                        n = 0;
                    ok:
                        if (n > 0) {
                            int skip2;
                            s8 run;
                            u8 i, nr, left;
                            s8 *p;
                            int cnt;

                            {
                                int x = cell->m_x << 12;
                                int nx = s->m_nx;
                                int v = *(int *)cell;
                                int nz = s->m_nz;

                                MULSHIFT(x, nz, 12);
                                MULSHIFT((v >> 16) << 12, nx, 12);
                            }
                            skip2 = -1;
                            run = c.m_run;
                            i = c.m_i;
                            nr = c.m_n;
                            left = c.m_left;
                            p = c.m_p;
                            cnt = s->m_count;
                            while (n > 0) {
                                short f = cell->m_flags;
                                int k;

                                if (!(f & 0x8000)) {
                                    if (cnt) {
                                        *la++ = cell;
                                    } else {
                                        *lb++ = cell;
                                    }
                                    cell->m_flags = f | 0x8000;
                                }
                                if (skip2 <= 0) {
                                    if (left != 0 && run > 0) {
                                        k = left = left - 1;
                                    } else {
                                        k = 0;
                                        if (left == 0) {
                                            i++;
                                            p++;
                                            if (i >= nr) {
                                                k = -128;
                                            }
                                        }
                                        if (k == 0) {
                                            run = *p;
                                            if (run < 0) {
                                                k = run;
                                                if (i + 1 < nr) {
                                                    p++;
                                                    run = *p;
                                                    i++;
                                                    left = run - 1;
                                                } else {
                                                    left = 0xFF;
                                                }
                                            } else {
                                                k = left = left - 1;
                                            }
                                        }
                                    }
                                    skip2 = k - 1;
                                } else {
                                    k = skip2;
                                    skip2--;
                                    left--;
                                }
                                if (k < 0) {
                                    n += k;
                                    if (n <= 0) {
                                        break;
                                    }
                                    cell++;
                                    skip2 = -1;
                                } else {
                                    cell++;
                                    n--;
                                }
                            }
                        }
                    }
                }
            }
            xa -= sa;
            xb -= sb;
            s->m_z -= 0x1000;
            s->m_h += 0x1000;
        } while (s->m_h < 0);
        if (s->m_up) {
            int k = 0x1000 - s->m_h;

            xa += sa - MULSHIFT(sa, k, 12);
            xb += sb - MULSHIFT(sb, k, 12);
        }
    }
    r->m_28 = (int)la;
    r->m_2C = (int)lb;
    r->m_30 = m30;
    *pxa = xa;
    *pxb = xb;
    c.m_runs = 0;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_06", func_8001EAF4);
#endif

/* The static racer's last user gone: destroyed. */
void func_8001F090(void) {
    if (--D_800CA7D0 == 0) {
        func_8001D180((Racer *)&D_800CA7D8, 2);
    }
}

/* The static racer's first user: set up. */
void func_8001F0CC(void) {
    if (++D_800CA7D0 == 1) {
        func_8001D108((Racer *)&D_800CA7D8);
    }
}

void func_8001F10C(Particles *p) {
    Particle *q;
    int i;

    p->m_4B04 = 0;
    p->m_live = 0;
    p->m_4B0E = 0;
    p->m_4B08 = 0;
    i = 100;
    q = p->m_items;
    do {
        q->m_life = 0;
        q++;
    } while (--i);
    p->m_nlines = 0;
}

static inline void VecCopy06(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline int Rand06(void) {
    return D_800CA968[(u8)D_800C4D14++];
}

static inline void Spread06(Vector3 *v, short k) {
    int x = (Rand06() * k >> 12) - k / 2;
    int y = (Rand06() * k >> 12) - k / 2;
    int z = (Rand06() * k >> 12) - k / 2;

    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void VecSub06(Vector3 *d, Vector3 *a, Vector3 *b) {
    int ax = a->vx;
    int ay = a->vy;
    int az = a->vz;
    int bx = b->vx;
    int by = b->vy;
    int bz = b->vz;
    int x = ax - bx;
    int y = ay - by;
    int z = az - bz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecCopyP06(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

/* Particles of a kind along a segment: a step apart, as many a step as
 * the strength gives, spread around it and moving at a velocity. */
#ifdef NON_MATCHING
// 324 off, 100 aligned (137 before group 1x's greedy sweep), the shape is right: the sum's address (sp+0x70) is hoisted into $s7 where the original keeps the constant 16 there and the distance in $fp (ours spills it); the original hoists &pos into a spill slot (0x90) and keeps the kind's offset at 0x80; the first difference's loads are interleaved with its stores where the original loads all six first.
// func_80099574 as this function's original saw it: returning nothing
void func_80099574_v(Vector3 *v, int drag) __asm__("func_80099574");
void func_8001F13C(Particles *ps, int kind, Vector3 *to, Vector3 *from, Vector3 *vel,
                   int strength) {
    Vector3 pos, dir, v, o, w, ow;
    u32 t;
    int step, len, n, s;

    VecSub06(&dir, to, from);
    step = D_800C4994[kind].m_step;
    len = func_8009923C(&dir);
    if (len) {
        func_80098E9C(&dir);
    }
    func_80099574_v(&dir, step);
    VecCopyP06(&pos, from);
    {
        int sg = strength >> 31;

        s = (strength ^ sg);

        s -= sg;
    }
    if (s >= 0x1000) {
        s = 0x1000;
    }
    n = D_800C4994[kind].m_rate * s >> 12;
    t = 0;
    do {
        int i;

        for (i = n; i; i--) {
            int dt;
            int k;
            Particle *p;
            ParticleDef *d = &D_800C4994[kind];

            k = ps->m_4B04;
            Spread06(&o, d->m_spread);
            dt = (D_800D6100 << 12) / 1000;
            p = &ps->m_items[k];
            {
                Vector3 q;

                func_80099898(&q, vel, &o);
                VecCopy06(&v, &q);
            }
            func_800994F0(&v, dt * d->m_speed, 24);
            Spread06(&ow, d->m_posSpread);
            {
                Vector3 q;

                func_80099898(&q, &ow, &pos);
                p->m_28 = d->m_02;
                p->m_def = d;
                VecCopyP06(&p->m_pos, &q);
                VecCopyP06(&p->m_vel, &v);
                p->m_life = d->m_life[0] + (Rand06() * (d->m_life[1] - d->m_life[0]) >> 12);
                VecCopy06(&w, &q);
            }
            p->m_58 = d->m_18 + (Rand06() * (d->m_1A - d->m_18) >> 12);
            p->m_5C = d->m_34;
            p->m_fade = 0x40000 / p->m_life;
            {
                int m = d->m_mid ? d->m_mid : 1;
                int a;

                do {
                    a = d->m_a[1] - d->m_a[0];
                } while (0);
                p->m_a.m_shift[0] = 16;
                p->m_a.m_step[0] = a;
                p->m_a.m_step[0] = (a << 16) / m;
                a = d->m_b[1] - d->m_b[0];
                p->m_b.m_shift[0] = 16;
                p->m_b.m_step[0] = a;
                p->m_b.m_step[0] = (a << 16) / m;
                m = 0x1000 - (d->m_mid != 0x1000 ? d->m_mid : 1);
                a = d->m_a[2] - d->m_a[1];
                p->m_a.m_step[1] = a;
                p->m_a.m_shift[1] = 16;
                p->m_a.m_step[1] = (a << 16) / m;
                a = d->m_b[2] - d->m_b[1];
                p->m_b.m_shift[1] = 16;
                p->m_b.m_step[1] = a;
                p->m_b.m_step[1] = (a << 16) / m;
            }
            if (++k == 100) {
                k = 0;
            }
            ps->m_4B04 = k;
        }
        func_800997D0((long *)&pos, (long *)&dir);
        t += step;
    } while (t < (u32)len);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_06", func_8001F13C);
#endif

/* The particles' frame: moved, slowed, aged and faded; the live ones
 * counted. */
void func_8001F67C(Particles *ps) {
    int i = 100;
    Particle *p = ps->m_items;
    int dt = (D_800D6100 << 12) / 1000;
    int live = 0;

    do {
        int life = p->m_life;

        if (life) {
            if (dt < life) {
                int x = p->m_pos.vx;
                int y = p->m_pos.vy;
                int z = p->m_pos.vz;
                ParticleDef *d = p->m_def;

                p->m_prev.vx = x;
                p->m_prev.vy = y;
                p->m_prev.vz = z;
                {
                    int g = d->m_gravity * dt;
                    int vx = p->m_vel.vx;
                    int vy = p->m_vel.vy;
                    int vz = p->m_vel.vz;

                    x += vx;
                    y += vy;
                    z += vz;
                    p->m_pos.vx = x;
                    p->m_pos.vy = y;
                    p->m_pos.vz = z;
                    vy -= g >> 12;
                    p->m_vel.vy = vy;
                }
                func_80099574(&p->m_vel, d->m_drag);
                live++;
                p->m_alpha = 0x1000 - ((life * p->m_fade) >> 6);
                life -= dt;
            } else {
                life = 0;
            }
            p->m_life = life;
        }
        p++;
    } while (--i);
    ps->m_live = live;
}
