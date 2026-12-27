#include "common.h"
#include "langimg/frustum.h"
#include "langimg/race.h"
#include "langimg/ui.h"
#include "langimg/particle.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/bike.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "match.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-7-langimg-chunk06.md). */

extern "C" {
// A span of a triangle for FrustumScanSpan: its height and first row, which
// half, and the frustum's values it needs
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

extern int gGameTrack;
void FrustumScanSpan(Frustum *r, int *xa, int sa, int *xb, int sb, struct Span06 *s);
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
}

static inline void VecSet(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* A frustum set up: its ranges and arrays, three planes on its own normals,
 * its frame from the angle m_150. */
void FrustumSetup(Frustum *r, int n0, int n1, int a, int b, int c, int d, int e, int f, int g,
                  int h) {
    Plane *p, *q;
    int i, j;

    r->m_farMax = a << 12;
    r->m_164 = e;
    r->m_158 = c;
    r->m_17C = c;
    r->m_154 = b - e;
    r->m_178 = b;
    r->m_baseHalfFov = (d << 12) / 360;
    FrustumSetView(r, a << 12, r->m_baseHalfFov, 0x800, 0);
    r->m_16C = r->m_144;
    FrustumFree(r);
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
    FrustumClearCells(r);
    q = p = new Plane[3];
    i = 2;
    do {
        PlaneInit(q);
        q++;
    } while (--i != -1);
    r->m_planes = p;
    for (j = 0; j < 3; j++) {
        r->m_planes[j].m_n = &r->m_normals[j];
    }
    VecSet(&r->m_34, -gSinCosTable[r->m_halfFov & 0xFFF][1] << 14, 0,
           -gSinCosTable[r->m_halfFov & 0xFFF][0] << 14);
    VecSet(&r->m_40, 0, 0, -0x4000000);
    VecSet(&r->m_4C, gSinCosTable[r->m_halfFov & 0xFFF][1] << 14, 0,
           -gSinCosTable[r->m_halfFov & 0xFFF][0] << 14);
    VecSet(&r->m_70, 0, 0, 0);
    VecSet(&r->m_7C, 0, 0, 0);
    VecSet(&r->m_88, 0, 0, 0);
}

/* The frustum's arrays freed. */
void FrustumFree(Frustum *r) {
    if (r->m_00) {
        delete[] r->m_00;
        r->m_00 = 0;
    }
    if (r->m_04) {
        delete[] r->m_04;
        r->m_04 = 0;
    }
    if (r->m_planes) {
        delete[] r->m_planes;
        r->m_planes = 0;
    }
}

void FrustumClearCells(Frustum *r) {
    if (r->m_08) {
        memset(r->m_00, 0, r->m_08 * 4);
    }
}

/* The frustum placed by a matrix: its side axes from its slot's angle, its
 * planes' normals and distances, and its outline's ten points, each
 * rotated, then moved by the translation. */
void FrustumTransform(Frustum *r, MATRIX *m) {
    Vector3 p;
    Vector3 a, b, c, d, e, f, g, h, t, k;
    volatile int u; // never used: its 4 bytes come before the spill slot, as in the original
    Plane *pl;
    int i;
    int w, s, x;

    if (r->m_lens) {
        int j = (r->m_lens->m_38 / 2) & 0xFFF;

        VecSet(&r->m_58, 0, -gSinCosTable[j][1] << 14, -gSinCosTable[j][0] << 14);
        VecSet(&r->m_64, 0, gSinCosTable[j][1] << 14, -gSinCosTable[j][0] << 14);
    }
    GTE_SET_RT_V(m);
    pl = r->m_planes;
    for (i = 0; i < 3; i++, pl++) {
        Vector3 *pp = &p;

        VecRotateGte((Vector3 *)(&r->m_34 + i), pl->m_n);
        VecRotateGte((Vector3 *)(&r->m_70 + i), pp);
        VecAdd(pp, (Vector3 *)m->t);
        pl->m_d = -(MULSHIFT(pl->m_n->vx, p.vx, 26) + MULSHIFT(pl->m_n->vy, p.vy, 26) +
                    MULSHIFT(pl->m_n->vz, p.vz, 26));
    }
    r->m_138 = (r->m_164 << 13) / gSinCosTable[r->m_halfFov & 0xFFF][0];
    VecSet(&t, 0, 0, -r->m_138 << 12);
    w = s = r->m_164 * 4096;
    if (gRace && !(gRace->m_race->m_00 & 0xA8) && gGameTrack != 0x10 && gGameTrack != 8) {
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
    b.vz = a.vz = r->m_far / 2;
    c.vx = -r->m_148 / 2 - s;
    d.vx = -c.vx;
    c.vz = d.vz = r->m_far;
    h.vx = r->m_14C + s / 4 * 5;
    g.vx = -h.vx;
    h.vy = g.vy = 0;
    h.vz = g.vz = r->m_158 * 3 << 10;
    VecRotateGte(&t, &r->m_C0);
    VecAdd(&r->m_C0, (Vector3 *)m->t);
    VecRotateGte(&a, &r->m_outline[0]);
    VecAdd(&r->m_outline[0], (Vector3 *)m->t);
    VecRotateGte(&b, &r->m_outline[1]);
    VecAdd(&r->m_outline[1], (Vector3 *)m->t);
    VecRotateGte(&c, &r->m_outline[2]);
    VecAdd(&r->m_outline[2], (Vector3 *)m->t);
    VecRotateGte(&d, &r->m_outline[3]);
    VecAdd(&r->m_outline[3], (Vector3 *)m->t);
    VecRotateGte(&e, &r->m_outline[4]);
    VecAdd(&r->m_outline[4], (Vector3 *)m->t);
    VecRotateGte(&f, &r->m_outline[5]);
    VecAdd(&r->m_outline[5], (Vector3 *)m->t);
    VecRotateGte(&k, &r->m_outline[6]);
    VecAdd(&r->m_outline[6], (Vector3 *)m->t);
    VecRotateGte(&g, &r->m_outline[7]);
    VecAdd(&r->m_outline[7], (Vector3 *)m->t);
    VecRotateGte(&h, &r->m_outline[8]);
    VecAdd(&r->m_outline[8], (Vector3 *)m->t);
}

/* Whether v is inside the frustum's three planes; its depth past the
 * second. */
int FrustumContains(Frustum *r, Vector3 *v, int lo, int hi, int *depth) {
    int ok = 1;
    int i;

    for (i = 0; i < 3; i++) {
        int d = PlaneDist(&r->m_planes[i], v);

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

/* The frustum's distance (or its own), and its planes' normals as the
 * light matrix. */
void FrustumCullBegin(Frustum *r, int dist) {
    MATRIX m;

    r->m_culling = 1;
    r->m_cullDist = dist ? dist >> 8 : r->m_far >> 8;
    m.m[0][0] = r->m_planes[0].m_n->vx >> 14;
    m.m[0][1] = r->m_planes[0].m_n->vy >> 14;
    m.m[0][2] = r->m_planes[0].m_n->vz >> 14;
    m.m[1][0] = r->m_planes[1].m_n->vx >> 14;
    m.m[1][1] = r->m_planes[1].m_n->vy >> 14;
    m.m[1][2] = r->m_planes[1].m_n->vz >> 14;
    m.m[2][0] = r->m_planes[2].m_n->vx >> 14;
    m.m[2][1] = r->m_planes[2].m_n->vy >> 14;
    m.m[2][2] = r->m_planes[2].m_n->vz >> 14;
    GTE_SET_LIGHT_M(&m);
}

void FrustumCullEnd(Frustum *r) {
    r->m_culling = 0;
}

/* Whether a sphere is in front of the camera, in the light matrix's
 * frame. */
int FrustumSphereVisible(Frustum *r, Vector3 *p, int radius) {
    int x = p->vx;
    int y = p->vy;
    int z = p->vz;
    int ok;

    x -= gCamera->m_pos.vx;
    y -= gCamera->m_pos.vy;
    z -= gCamera->m_pos.vz;
    x >>= 8;
    y >>= 8;
    z >>= 8;
    GTE_SET_IR(x, y, z);
    GTE_MVMVA_LIR();
    GTE_GET_MAC(x, y, z);
    radius >>= 8;
    ok = x < radius && y < radius && z < radius;
    if (r->m_cullDist >= 0) {
        int v = 0;

        if (ok) {
            v = -y < r->m_cullDist + radius;
        }
        ok = v;
    }
    return ok;
}

/* FrustumSphereVisible for n spheres, stride bytes apart. */
void FrustumSpheresVisible(Frustum *r, Sphere *s, int n, u8 *out, int stride) {
    for (; n; n--) {
        *out++ = FrustumSphereVisible(r, &s->m_pos, s->m_radius);
        s = (Sphere *)((u8 *)s + stride);
    }
}

/* The frustum's outline as six triangles on the ground, scaled down by
 * m_164, handed to FrustumScanTriangles with the other arguments. */
void FrustumScanGround(Frustum *r, int a, int b, int c, int *d, int *e, int *f) {
    Vector3 t[6][3];
    int i = 18;

    while (i--) {
    }
    t[0][0].vx = r->m_outline[4].vx / r->m_164;
    t[0][0].vz = r->m_outline[4].vz / r->m_164;
    t[0][1].vx = r->m_outline[8].vx / r->m_164;
    t[0][1].vz = r->m_outline[8].vz / r->m_164;
    t[0][2].vx = r->m_outline[5].vx / r->m_164;
    t[0][2].vz = r->m_outline[5].vz / r->m_164;
    t[1][0].vx = r->m_outline[4].vx / r->m_164;
    t[1][0].vz = r->m_outline[4].vz / r->m_164;
    t[1][1].vx = r->m_outline[7].vx / r->m_164;
    t[1][1].vz = r->m_outline[7].vz / r->m_164;
    t[1][2].vx = r->m_outline[8].vx / r->m_164;
    t[1][2].vz = r->m_outline[8].vz / r->m_164;
    t[2][0].vx = r->m_outline[1].vx / r->m_164;
    t[2][0].vz = r->m_outline[1].vz / r->m_164;
    t[2][1].vx = r->m_outline[8].vx / r->m_164;
    t[2][1].vz = r->m_outline[8].vz / r->m_164;
    t[2][2].vx = r->m_outline[7].vx / r->m_164;
    t[2][2].vz = r->m_outline[7].vz / r->m_164;
    t[3][0].vx = r->m_outline[1].vx / r->m_164;
    t[3][0].vz = r->m_outline[1].vz / r->m_164;
    t[3][1].vx = r->m_outline[7].vx / r->m_164;
    t[3][1].vz = r->m_outline[7].vz / r->m_164;
    t[3][2].vx = r->m_outline[0].vx / r->m_164;
    t[3][2].vz = r->m_outline[0].vz / r->m_164;
    t[4][0].vx = r->m_outline[1].vx / r->m_164;
    t[4][0].vz = r->m_outline[1].vz / r->m_164;
    t[4][1].vx = r->m_outline[0].vx / r->m_164;
    t[4][1].vz = r->m_outline[0].vz / r->m_164;
    t[4][2].vx = r->m_outline[2].vx / r->m_164;
    t[4][2].vz = r->m_outline[2].vz / r->m_164;
    t[5][0].vx = r->m_outline[1].vx / r->m_164;
    t[5][0].vz = r->m_outline[1].vz / r->m_164;
    t[5][1].vx = r->m_outline[2].vx / r->m_164;
    t[5][1].vz = r->m_outline[2].vz / r->m_164;
    t[5][2].vx = r->m_outline[3].vx / r->m_164;
    t[5][2].vz = r->m_outline[3].vz / r->m_164;
    FrustumScanTriangles(r, a, b, c, d, e, f, &t[0][0], 6);
}

/* zmax declared before the vertices, the cut's z0 - zmax in its own local
 * and the do-while (a macro's, likely) came from the permuter and sweeps;
 * the far half's cut is its own local (d) too
 * (docs/matching/issue-7-langimg-chunk06.md). */
/* The frustum's ground triangles walked: each one's vertices turned so the
 * first is the farthest (z), cut at the frustum's last row, its two halves
 * handed to FrustumScanSpan with their edges' slopes (16.12, x per z); what
 * that adds to the frustum's counts at 0x28 to 0x30 is added (in quarters)
 * to *pa, *pb and *pc, and their sum returned. */
int FrustumScanTriangles(Frustum *r, int a, int b, int c, int *pa, int *pb, int *pc, Vector3 *tris,
                         int n) {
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
    s.m_nx = r->m_planes[1].m_n->vx >> 14;
    s.m_nz = r->m_planes[1].m_n->vz >> 14;
    s.m_d = r->m_planes[1].m_d;
    s.m_k = r->m_164 * s.m_nx;
    s.m_138 = r->m_138;
    s.m_cx = r->m_C0.vx;
    s.m_cz = r->m_C0.vz;
    s.m_158 = r->m_158;
    s.m_154 = r->m_154;
    s.m_15C = r->m_far >> 12;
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
                    FrustumScanSpan(r, &xa, sa, &xb, sb, &s);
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
                    FrustumScanSpan(r, &xa, sa, &xb, sb, &s);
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
                FrustumScanSpan(r, &xa, sa, &xb, sb, &s);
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
                FrustumScanSpan(r, &xa, sa, &xb, sb, &s);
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

/* The walk is written with gotos in the original's block order; the
 * walk's cell index is its own int after the cursor (so r->m_30, the
 * second half-slope and the width take 0x34 to 0x3C). */
/* A triangle half's rows walked (FrustumScanTriangles): each row's span of
 * columns, xa to xb widened by half a slope each way and clipped to the
 * frustum's width, looked up in the row's run-length table (runs of cells,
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

void FrustumScanSpan(Frustum *r, int *pxa, int sa, int *pxb, int sb, Span06 *s) {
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
    cells = *(Cell06 **)(*(u8 **)((u8 *)gRace + 0xC70) + 0x24);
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
                    // Each t pinned to the original's $a1: as pseudos they outrank s->m_z
                    // (loaded for the test above, kept for the row) for $v1
                    register int t asm("$5") = xa - ha;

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
                        register int t asm("$5") = xb - hb;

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
                        // The row first, as the original, and in rp itself: a pseudo of
                        // its own outranks the columns' quotients' temporaries (and takes
                        // $v0); in rp it gets the original's $a1 after them, and the index
                        // is added first (addu $a1, $v0, $v1)
                        rp = (Row06 **)(s->m_z / 4096);
                        x0 /= 4096;
                        x1 /= 4096;
                        rp = (Row06 **)((int)rp * 4 + r->m_1C);
                        n = x1 - x0;
                        if (*rp != 0) {
                            // skip set first (sched keeps the copy above the constants, as
                            // the original), seen before left (their order there too)
                            int skip = x0;
                            int filled = 0;
                            int off = -0x100;
                            int seen = 0;
                            int left = 0;
                            int i = 1;
                            int nr;
                            int *pidx = &idx;
                            s8 *p;
                            // run pinned to $a1: skip inherits x0's preference for $a1 (x0 is
                            // copied from the pinned t), and global alloc keeps it from run,
                            // which then takes $a2 (the original's p) and rotates the walk's
                            // registers
                            register int run asm("$5");
                            int start;
                            int k;
                            u8 nx;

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
                            {
                                // $v1 for the difference: with run a hard register dying
                                // here, local alloc would put it in $a1
                                register int d asm("$3") = run - skip;

                                off = d - 1;
                            }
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

/* The static frustum's last user gone: destroyed. */
void FrustumStaticFini(void) {
    if (--gFrustumRefs == 0) {
        FrustumDelete((Frustum *)&gFrustumSmall, 2);
    }
}

/* The static frustum's first user: set up. */
void FrustumStaticInit(void) {
    if (++gFrustumRefs == 1) {
        FrustumInit((Frustum *)&gFrustumSmall);
    }
}

/* The end of the frustum's file: its uninitialized globals (docs/data_map.md,
 * ".bss"; gFrustum aligned to 8 after the users count, as ASPSX did), and the
 * names other chunks read four of gFrustum's words by. */
int gFrustumRefs;
Frustum gFrustum;
__asm__(".globl gFrustumFar, D_800CA940, D_800CA948, D_800CA94C");
SECOND_NAME("gFrustumFar", "gFrustum + 0x15C");
SECOND_NAME("D_800CA940", "gFrustum + 0x168");
SECOND_NAME("D_800CA948", "gFrustum + 0x170");
SECOND_NAME("D_800CA94C", "gFrustum + 0x174");

void ParticlesReset(Particles *p) {
    Particle *q;
    int i;

    p->m_next = 0;
    p->m_live = 0;
    p->m_drawn = 0;
    p->m_streaks = 0;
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

// The particles' kinds and the next random fraction: the particles' .data (0x800C4994)
ParticleDef gParticleDefs[14] = {
    {0,
     38,
     1,
     0,
     1,
     409,
     0,
     -614,
     4096,
     409,
     819,
     20,
     30,
     {3072, 6553, 8192},
     {3072, 6553, 8192},
     2048,
     {1600, 2400},
     0,
     409,
     0,
     0x2E303030,
     0xA0A0A,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     1,
     409,
     0,
     -614,
     4096,
     409,
     819,
     20,
     30,
     {3072, 6553, 8192},
     {3072, 6553, 8192},
     2048,
     {1600, 2400},
     0,
     409,
     0,
     0x2E303030,
     0xA0A0A,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     1,
     819,
     0,
     -81,
     4096,
     2867,
     0,
     20,
     25,
     {1228, 6144, 7372},
     {1228, 6144, 7372},
     1228,
     {2000, 2600},
     0,
     409,
     0,
     0x2E6E7880,
     0x6E7880,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     1,
     819,
     0,
     -81,
     4096,
     2867,
     0,
     20,
     25,
     {1228, 6144, 7372},
     {1228, 6144, 7372},
     1228,
     {2000, 2600},
     0,
     409,
     0,
     0x2E6E7880,
     0x6E7880,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     40,
     0,
     0,
     1,
     819,
     0,
     81,
     4096,
     5734,
     1638,
     15,
     20,
     {2457, 5734, 12288},
     {2457, 5734, 12288},
     0,
     {1000, 3800},
     0,
     614,
     0,
     0x2E46465A,
     0x414156,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     40,
     0,
     0,
     10,
     819,
     0,
     81,
     4096,
     5734,
     1638,
     15,
     20,
     {2457, 5734, 12288},
     {2457, 5734, 12288},
     1228,
     {3500, 4000},
     0,
     614,
     0,
     0x2E46465A,
     0x414156,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     10,
     819,
     0,
     81,
     4096,
     5734,
     1638,
     15,
     20,
     {2457, 5734, 12288},
     {2457, 5734, 12288},
     0,
     {1000, 3800},
     0,
     614,
     0,
     0x2E46465A,
     0x414156,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     41,
     0,
     0,
     1,
     819,
     0,
     3317,
     4096,
     4096,
     409,
     6,
     6,
     {819, 4096, 0},
     {819, 4096, 0},
     3276,
     {1000, 1500},
     0,
     2048,
     0,
     0x2E646464,
     0x646464,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     42,
     0,
     0,
     4,
     409,
     0,
     3317,
     4096,
     4096,
     409,
     6,
     6,
     {819, 4096, 0},
     {819, 4096, 0},
     3276,
     {1000, 1500},
     0,
     2048,
     0,
     0x2E646464,
     0x646464,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     43,
     0,
     0,
     1,
     819,
     0,
     204,
     4096,
     4096,
     409,
     15,
     25,
     {2457, 4096, 8192},
     {2457, 4096, 0},
     3276,
     {1000, 1500},
     0,
     819,
     0,
     0x2E6E8080,
     0x6E8080,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     44,
     0,
     0,
     1,
     819,
     0,
     409,
     4096,
     2252,
     0,
     18,
     22,
     {2048, 4096, 8192},
     {2048, 4096, 0},
     0,
     {1500, 2000},
     0,
     1146,
     0,
     0x2C505050,
     0x3C3C3C,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     45,
     1,
     0,
     4,
     409,
     0,
     40181,
     4096,
     4096,
     0,
     2,
     2,
     {4096, 4096, 4096},
     {4096, 4096, 4096},
     0,
     {700, 700},
     0,
     409,
     0,
     0x2C090C12,
     0x90C12,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     2,
     409,
     0,
     -4505,
     4096,
     4096,
     0,
     2,
     30,
     {4096, 4096, 4096},
     {4096, 4096, 4096},
     0,
     {1000, 1200},
     0,
     0,
     0,
     0x2E3C1E1E,
     0x0,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     4,
     409,
     0,
     40181,
     4096,
     4096,
     0,
     2,
     2,
     {4096, 4096, 4096},
     {4096, 4096, 4096},
     0,
     {700, 700},
     0,
     409,
     0,
     0x2C090C12,
     0x90C12,
     {0xFF, 0x7F, 0x0, 0x0}},
};
u16 gRandomFractionNext = 0;

// gRandomFractions as a small object (ParticlesEmit, group D79, as gParticleDefs in D53): the
// table's address hoisted out of the particle loop is one la into $s4, as the original's
extern short gRandomFractionsSmall __asm__("gRandomFractions");

static inline int Rand06(void) {
    return (&gRandomFractionsSmall)[(u8)gRandomFractionNext++];
}

static inline void Spread06(Vector3 *v, short k) {
    int x = (Rand06() * k >> 12) - k / 2;
    int y = (Rand06() * k >> 12) - k / 2;
    int z = (Rand06() * k >> 12) - k / 2;

    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// Each difference in a's own variable, set twice (ParticlesEmit's dir, group D57): set once, the
// six loads and three subtractions were births sched1 raised to just above their uses, between the
// stores; set twice they stay above them, all six loads first, as the original
static inline void VecSub06(Vector3 *d, Vector3 *a, Vector3 *b) {
    int x = a->vx;
    int y = a->vy;
    int z = a->vz;
    x -= b->vx;
    y -= b->vy;
    z -= b->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// d = a + b through a sum of its own (ParticlesEmit's speed, group D50: through the inline the
// call builds &q in a0; written in the loop's body, CSE gives it and the second sum's &q one
// pseudo, which loop hoists into a saved register). VecAddTo called as void (ParticlesEmit, group
// D102): its unused result no longer sets $v0, so dt's sign (sra 31), which dies in the call's
// delay slot, can take $v0 as the original's (local alloc stretches a life an insn past its end)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");
static inline void VecAddCopy06(Vector3 *d, Vector3 *a, Vector3 *b) {
    Vector3 q;

    VecAddToV(&q, a, b);
    VecCopy06(d, &q);
}

// VecCopyP06 with the first word read by the caller (ParticlesEmit's position, group D94)
static inline void VecCopyPX06(Vector3 *d, int x, Vector3 *s) {
    d->vx = x;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyP06(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

// The copy's x pinned to $v1 (group D79): free, it took $v0 (local alloc's first pick, ahead of
// y); pinned, y takes $v0, z $a1 and &pos $v1 after x dies, as the original
static inline void VecCopyX06(Vector3 *d, Vector3 *s) {
    register int x asm("$3") = s->vx;

    d->vx = x;
    d->vy = s->vy;
    d->vz = s->vz;
}

// VecMulFix32 as this function's original saw it: returning nothing
// gParticleDefs as a small object (D55's lead, group D53): its address is built with one la
// (lui and addiu into one register) as the original's, where the array's split it in two
extern int gParticleDefsSmall __asm__("gParticleDefs");
void VecMulFix32V(Vector3 *v, int drag) __asm__("VecMulFix32");
/* Particles of a kind along a segment: a step apart, as many a step as
 * the strength gives, spread around it and moving at a velocity. */
void ParticlesEmit(Particles *ps, int kind, Vector3 *to, Vector3 *from, Vector3 *vel,
                   int strength) {
    Vector3 pos, dir, v, o, w, ow;
    // The kind's entry first and step, len and n declared where they are set (group D53): the
    // kind's offset is then a pseudo before theirs, and reload gives it the first spill slot
    // (0x80), then the step, len and n, as the original
    ParticleDef *pd = &((ParticleDef *)&gParticleDefsSmall)[kind];
    u32 t;
    int s;

    VecSub06(&dir, to, from);
    int step = pd->m_step;
    int len = VecLength(&dir);
    if (len) {
        VecNormalize(&dir);
    }
    VecMulFix32V(&dir, step);
    // one more reference for strength (no instruction): above pd in global alloc, $s2
    KEEP_LIVE(strength);
    VecCopyX06(&pos, from);
    {
        // three pseudos set once: sched1 puts each just above its use, below the copy
        int sg = strength >> 31;
        int u = strength ^ sg;

        s = u - sg;
    }
    // the clamp into c (the original's $v1, s in $v0): the copy is the else arm's, which reorg
    // takes into bnez's delay slot; OPAQUE keeps jump.c from setting c = s before the test
    int c;

    if (s >= 0x1000) {
        c = 0x1000;
        OPAQUE(c);
    } else {
        c = s;
    }
    int n = pd->m_rate * c >> 12;
    t = 0;
    do {
        int i;

        for (i = n; i; i--) {
            int dt;
            int k;
            // The slot's address in two steps (groups D81, D102): k * 96 + ps (an int sum, the
            // index first), then the 0x2584 added in place after the second sum, as the original's.
            // p set twice: CSE can't fold the 0x2584 into the stores' offsets, and the sum isn't a
            // birth (a set-once value sched1 sinks to its use), so it stays above the timer's load
            // and k * 96 in $v0 dies before the timer takes $v0
            Particle *p;
            // The second sum's &pos through a pointer set first in the inner loop (group D64): loop
            // hoists it to the inner loop's entry, after its test, and reload spills it there (0x90),
            // as the original; set at the outer loop's top, CSE shared it with the copy's &pos
            Vector3 *pp = &pos;
            ParticleDef *d = &((ParticleDef *)&gParticleDefsSmall)[kind];

            // dt first (its divisor's constant is hoisted before the table's), then k read before
            // the spread (group D102): egcs's anti_dependence lets a field load through a pointer
            // pass a plain global's store, so neither the load nor k * 96 waits for the spread's
            // gRandomFractionNext stores (read after one, true_dependence ties it to it)
            dt = (gTimerFrameMs << 12) / 1000;
            k = ps->m_next;
            Spread06(&o, d->m_spread);
            p = (Particle *)(k * 96 + (int)ps);
            VecAddCopy06(&v, vel, &o);
            VecMulShift(&v, dt * d->m_speed, 24);
            Spread06(&ow, d->m_posSpread);
            {
                Vector3 q;

                VecAddTo(&q, &ow, pp);
                // A workaround (group D94): q.vx and d->m_02 read before the stores, as the
                // original's loads. p's base is unknown to alias analysis (the sum of the
                // argument and k * 96 has none), so d's load can't pass the store to p->m_def
                int qx = q.vx;
                u16 m02 = d->m_02;
                p = (Particle *)((u8 *)p + 0x2584);
                p->m_def = d;
                p->m_28 = m02;
                VecCopyPX06(&p->m_pos, qx, &q);
                VecCopyP06(&p->m_vel, &v);
                p->m_life = d->m_life[0] + (Rand06() * (d->m_life[1] - d->m_life[0]) >> 12);
                VecCopy06(&w, &q);
            }
            p->m_58 = d->m_18 + (Rand06() * (d->m_1A - d->m_18) >> 12);
            p->m_5C = d->m_34;
            p->m_fade = 0x40000 / p->m_life;
            {
                int m = d->m_mid ? d->m_mid : 1;
                // a and b: one ramp each, in $a0 and $a1 as the original (a pinned: free it takes
                // $a1 with b); each difference into the variable, then the subtraction
                register int a asm("$4");
                int b;

                a = d->m_a[1];
                a -= d->m_a[0];
                p->m_a.m_step[0] = a;
                p->m_a.m_shift[0] = 16;
                p->m_a.m_step[0] = (a << 16) / m;
                b = d->m_b[1];
                b -= d->m_b[0];
                p->m_b.m_step[0] = b;
                p->m_b.m_shift[0] = 16;
                p->m_b.m_step[0] = (b << 16) / m;
                // in two statements: in one, fold makes it mid != 0x1000 ? 0x1000 - mid : 0xFFF
                m = d->m_mid != 0x1000 ? d->m_mid : 1;
                m = 0x1000 - m;
                a = d->m_a[2];
                a -= d->m_a[1];
                p->m_a.m_step[1] = a;
                p->m_a.m_shift[1] = 16;
                p->m_a.m_step[1] = (a << 16) / m;
                b = d->m_b[2];
                b -= d->m_b[1];
                p->m_b.m_step[1] = b;
                p->m_b.m_shift[1] = 16;
                p->m_b.m_step[1] = (b << 16) / m;
            }
            if (++k == 100) {
                k = 0;
            }
            ps->m_next = k;
        }
        VecAdd(&pos, &dir);
        t += step;
    } while (t < (u32)len);
}

/* The particles' frame: moved, slowed, aged and faded; the live ones
 * counted. */
void ParticlesStep(Particles *ps) {
    int i = 100;
    Particle *p = ps->m_items;
    int dt = (gTimerFrameMs << 12) / 1000;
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
                VecMulFix32(&p->m_vel, d->m_drag);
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
