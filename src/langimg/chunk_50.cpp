#include "common.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/cobjet.h"

// The model's primitives CanimSide sets (cobjet.h's gModels' items, as this chunk reads them)
// A primitive of the model (28 bytes)
struct Prim50 {
    u8 m_00[8];
    union {
        u32 *m_08;
        u8 m_08c[4]; // as a colour
    };
    u8 m_0C, m_0D;
    short m_0E;
    u8 m_10, m_11;
    short m_12;
    u8 m_14, m_15, m_16, m_17;
    u32 m_18; // flags: 0x18000000, the count; 0x20004
};
struct Shape50 {
    u8 m_00[0x1C];
    Prim50 *m_1C;
};
struct Mdl50 {
    u8 m_00[4];
    Shape50 *m_04;
};

extern "C" {
void func_80015E04(Prim50 *p);
}

// A model's primitives
#define PRIMS50(m) (((Mdl50 *)(m))->m_04->m_1C)

static inline void Halve50(SVECTOR *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    v->vx = x >> 1;
    v->vy = y >> 1;
    v->vz = z >> 1;
}

static inline void VecCopyL50(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

CanimMoveKey *CanimMoveNewKey(void) {
    return CanimMoveKeyInit((CanimMoveKey *)operator new(0x20));
}

/* A matrix looking from a to b (or along the way it last moved). */
void CanimMoveFacePath(CanimMove *o, MATRIX *out, Vector3 *a, Vector3 *b) {
    Vector3 z;
    Vector3 d;
    Vector3 *pz = &z;
    Vector3 *pd = &d;

    pz->vx = 0;
    pz->vy = 0;
    pz->vz = 0;
    VecSubTo(pd, b, a);
    if (VecEqual(pd, pz)) {
        VecCopyL50(&d, &o->m_dir);
    }
    if (!VecEqual(pd, pz)) {
        MATRIX m;

        MatLookAt(&m, pz, pd);
        *out = m;
        o->m_moveFlags = (o->m_moveFlags & ~0xF00) | 0x100;
    }
    VecCopyL50(&o->m_dir, &d);
}

#ifdef NON_MATCHING
// 98 off, 47 aligned since group 4z's greedy sweep (four `do { } while (0)`s and two swaps), from 63.
// The position half matches; the turn's differs (116 off; 63 aligned, 13 instructions short):
// the turn read into ints before the copy of the old turn, and the products' inputs as ints, give
// the original's signed loads and sign extensions. Left: the original sign-extends each product
// before storing it (`int r = (short)MULSHIFT(...)` gives that, 68 aligned, but its sums then
// load the old turn unsigned), reads the copy's x once into a register and its y and z through a
// pointer to the copy as lhu + sll/sra (each time, the add back too), and the turn's first read
// isn't taken from the compare before it (ours loads a->x again in the compare's delay slot).
/* Its position m_progress of the way from the step's start to v, and the same for its angles
 * to a (m_moveFlags and m_turnFlags marked). */
void CanimMoveLine(CanimMove *o, Vector3 *v, SVECTOR *a) {
    if (VecNotEqual(v, &o->m_lastPos)) {
        Vector3 d;
        Vector3 p;
        Vector3 q;

        d = o->m_lastPos;
        VecSub(v, &d);
        {
            int k = o->m_progress;

            p.vx = MULSHIFT(k, v->vx, 16);
            p.vy = MULSHIFT(k, v->vy, 16);
            p.vz = MULSHIFT(k, v->vz, 16);
        }
        VecAddTo(&q, &o->m_lastPos, &p);
        VecCopyL50(&o->m_pos, &q);
        VecAdd(v, &d);
        o->m_moveFlags = (o->m_moveFlags & 0xFFFF0FFF) | 0x1000;
    }
    if (!o->m_facePath) {
        int ch = 0;
        SVECTOR *c = &o->m_lastAng;

        if (a->vx != c->vx || a->vy != c->vy || a->vz != c->vz) {
            ch = 1;
        }
        if (ch) {
            SVECTOR t;
            SVECTOR r;
            SVECTOR u;

            int x = a->vx;
            int y = a->vy;
            int z = a->vz;

            t = o->m_lastAng;
            do {
                x -= t.vx;
            } while (0);
            do {
                y -= t.vy;
            } while (0);
            do {
                z -= t.vz;
            } while (0);
            a->vx = x;
            a->vy = y;
            a->vz = z;
            {
                int k = o->m_progress;

                r.vx = MULSHIFT(k, (int)a->vx, 16);
                r.vy = MULSHIFT(k, (int)a->vy, 16);
                r.vz = MULSHIFT(k, (int)a->vz, 16);
            }
            do {
                u.vy = c->vy + r.vy;
            } while (0);
            u.vz = c->vz + r.vz;
            u.vx = c->vx + r.vx;
            o->m_ang = u;
            do {
                a->vx += t.vx;
            } while (0);
            a->vz += t.vz;
            a->vy += t.vy;
            o->m_turnFlags = (o->m_turnFlags & 0xFF000000) | 1;
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_50", CanimMoveLine);
#endif

/* The curve's tangents at the step's two ends: half the differences of the keys around them. */
void CanimMoveTangents(CanimMove *o) {
    CanimMoveKey *a = (CanimMoveKey *)o->m_key;
    CanimMoveKey *b = (CanimMoveKey *)o->m_nextKey;
    CanimMoveKey *c = (CanimMoveKey *)b->m_next;
    Vector3 p0;
    Vector3 p1;
    Vector3 p2;
    Vector3 p3;
    Vector3 t;

    VecCopyL50(&p0, ((CanimMoveKey *)a->m_prev)->m_pos);
    VecCopyL50(&p1, a->m_pos);
    VecCopyL50(&p2, b->m_pos);
    VecCopyL50(&p3, c->m_pos);
    VecSubTo(&t, &p2, &p0);
    VecCopyL50(&o->m_tan0, &t);
    VecSubTo(&t, &p3, &p1);
    VecCopyL50(&o->m_tan1, &t);
    VecShr(&o->m_tan0, 1);
    VecShr(&o->m_tan1, 1);
}

/* The same for its angles (the differences in ints, read into them first, so the halves are
 * read as signed). */
void CanimMoveAngleTangents(CanimMove *o) {
    CanimMoveKey *p = (CanimMoveKey *)o->m_key;
    CanimMoveKey *q = (CanimMoveKey *)o->m_nextKey;
    CanimMoveKey *pp = (CanimMoveKey *)p->m_prev;
    CanimMoveKey *qn = (CanimMoveKey *)q->m_next;
    SVECTOR a, b, c, d, t;

    a = *pp->m_ang;
    b = *p->m_ang;
    c = *q->m_ang;
    d = *qn->m_ang;
    {
        int x1 = c.vx;
        int y1 = c.vy;
        int z1 = c.vz;
        int x2 = d.vx;
        int y2 = d.vy;
        int z2 = d.vz;

        x1 -= a.vx;
        y1 -= a.vy;
        z1 -= a.vz;
        x2 -= b.vx;
        y2 -= b.vy;
        z2 -= b.vz;
        t.vx = x1;
        t.vy = y1;
        t.vz = z1;
        o->m_angTan0 = t;
        t.vx = x2;
        t.vy = y2;
        t.vz = z2;
        o->m_angTan1 = t;
    }
    Halve50(&o->m_angTan0);
    Halve50(&o->m_angTan1);
}

#ifdef NON_MATCHING
// 404 off, 290 aligned since group 4z's greedy sweep (swaps of the MULSHIFTs, three `do`s, a split), from 363.
// Compiled C, not hand-written (its `sub`s are MULSHIFT's). 363 off aligned, 3 instructions long:
// the turn's sums in ints (each partial sum stored from an int) give the original's sign
// extension of every product and partial sum (`s.x = a.x + b.x` alone is narrowed to a 16-bit add,
// no extensions), and the turn's inputs as ints its lh loads. Left: the original adds all nine
// before storing any; it loads m_10 twice (for u and t) and keeps a0 in $fp from the start, its
// sums' address arguments are spilled to the stack, and the temporaries take $s1/$s2 where ours
// take $t7/$s7 (o and the blend weights then move one register up).
/* Its position and angles on the curve from p0 to p1 (and a0 to a1), m_progress of the way
 * along: the cubic Hermite blend of the ends and the directions at them (27-bit fractions). */
void CanimMoveCurve(CanimMove *o, Vector3 *p0, Vector3 *p1, SVECTOR *a0, SVECTOR *a1,
                    CanimMoveKey *k) {
    CanimMoveKey *na = (CanimMoveKey *)o->m_key->m_prev;
    CanimMoveKey *nb;
    Vector3 pa;
    Vector3 pb;
    SVECTOR sa;
    SVECTOR sb;
    int h00, h01, h10, h11;

    VecCopyL50(&pa, na->m_pos);
    nb = (CanimMoveKey *)k->m_next;
    pb = *nb->m_pos;
    sa = *na->m_ang;
    sb = *nb->m_ang;
    {
        int u = o->m_progress << 11;
        int t = o->m_progress;
        int tt = MULSHIFT(t, t, 2);
        int ttt = MULSHIFT(t, tt, 19);

        tt >>= 3;
        h00 = ttt * 2 - tt * 3 + 0x8000000;
        h01 = tt * 3 - ttt * 2;
        h10 = ttt - tt * 2 + u;
        h11 = ttt - tt;
    }
    {
        Vector3 r;
        Vector3 a, b, c, d;
        Vector3 s3, s2, s1;

        a.vx = MULSHIFT(p0->vx, h00, 27);
        a.vy = MULSHIFT(p0->vy, h00, 27);
        b.vx = MULSHIFT(p1->vx, h01, 27);
        b.vy = MULSHIFT(p1->vy, h01, 27);
        a.vz = MULSHIFT(p0->vz, h00, 27);
        c.vx = MULSHIFT(o->m_tan0.vx, h10, 27);
        c.vy = MULSHIFT(o->m_tan0.vy, h10, 27);
        b.vz = MULSHIFT(p1->vz, h01, 27);
        d.vx = MULSHIFT(o->m_tan1.vx, h11, 27);
        d.vy = MULSHIFT(o->m_tan1.vy, h11, 27);
        c.vz = MULSHIFT(o->m_tan0.vz, h10, 27);
        d.vz = MULSHIFT(o->m_tan1.vz, h11, 27);
        VecAddTo(&s1, &a, &b);
        VecAddTo(&s2, &s1, &c);
        VecAddTo(&s3, &s2, &d);
        r = s3;
        VecCopyL50(&o->m_pos, &s3);
    }
    o->m_moveFlags = (o->m_moveFlags & 0xFFFF0FFF) | 0x1000;
    if (!o->m_facePath) {
        SVECTOR r;
        SVECTOR a, b, c, d;
        SVECTOR s3, s2, s1;

        a.vx = MULSHIFT((int)a0->vx, h00, 27);
        a.vy = MULSHIFT((int)a0->vy, h00, 27);
        b.vx = MULSHIFT((int)a1->vx, h01, 27);
        a.vz = MULSHIFT((int)a0->vz, h00, 27);
        do {
            b.vy = MULSHIFT((int)a1->vy, h01, 27);
        } while (0);
        b.vz = MULSHIFT((int)a1->vz, h01, 27);
        c.vx = MULSHIFT((int)o->m_angTan0.vx, h10, 27);
        c.vy = MULSHIFT((int)o->m_angTan0.vy, h10, 27);
        c.vz = MULSHIFT((int)o->m_angTan0.vz, h10, 27);
        d.vx = MULSHIFT((int)o->m_angTan1.vx, h11, 27);
        do {
            d.vy = MULSHIFT((int)o->m_angTan1.vy, h11, 27);
        } while (0);
        d.vz = MULSHIFT((int)o->m_angTan1.vz, h11, 27);
        {
            int x = a.vx + b.vx;
            int y = a.vy + b.vy;
            int z = a.vz + b.vz;

            s1.vx = x;
            s1.vy = y;
            s1.vz = z;
        }
        {
            int x = s1.vx;
            x += c.vx;
            int y = s1.vy + c.vy;
            int z = s1.vz + c.vz;

            s2.vy = y;
            s2.vx = x;
            do {
                s2.vz = z;
            } while (0);
        }
        {
            int x = s2.vx + d.vx;
            int y = s2.vy;
            do {
                y += d.vy;
            } while (0);
            int z = s2.vz + d.vz;

            s3.vx = x;
            s3.vy = y;
            s3.vz = z;
        }
        r = s3;
        o->m_ang = r;
        o->m_turnFlags = (o->m_turnFlags & 0xFF000000) | 1;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_50", CanimMoveCurve);
#endif

/* At its key at once: its position and angles, then kept as the step's start. */
void CanimMoveApplyKey(CanimMove *o) {
    CanimMoveKey *src = (CanimMoveKey *)o->m_key;

    if (src) {
        VecCopyL50(&o->m_pos, src->m_pos);
        o->m_ang = *src->m_ang;
        o->KeepState();
    }
}

/* The current position and angles kept as the step's start. */
void CanimMoveKeepState(CanimMove *o) {
    VecCopyL50(&o->m_lastPos, &o->m_pos);
    o->m_lastAng = o->m_ang;
}

CanimMoveCamera *CanimMoveCameraInit(CanimMoveCamera *o) {
    CanimBaseInit(o);
    CANIM_VTABLE(o) = &gCanimMoveVtable;
    o->m_facePath = 0;
    CANIM_VTABLE(o) = &gCanimMoveCameraVtable;
    o->m_id = 4;
    o->m_target = -1;
    return o;
}

/* Its target given to the camera it drives (an object with flag 0x8000), then moved. */
int CanimMoveCameraUpdate(CanimMoveCamera *o) {
    CobjetCameraMotion *p = (CobjetCameraMotion *)gCobjetAnimated;

    if (p->m_flags & 0x8000) {
        p->m_target = o->m_target;
    }
    return CanimMoveUpdate(o);
}

/* An angle brought within half a turn of b (in 4096ths). */
void CanimAngleNear(short *a, short b) {
    // The loop through a copy of the pointer keeps the angle in $a2 and the test after it reads
    // that register; the limit in a variable gives its addiu and slt (with a alone GCC reloads
    // the angle after the loop, and compares with slti)
    int h = 0x800;
    short *p = a;

    while (b < *p) {
        *p -= 0x1000;
    }
    if (h < b - *a) {
        *a += 0x1000;
    }
}

void CanimMoveCameraDelete(CanimMoveCamera *o, int f) {
    CanimMoveDelete(o, f);
}

CanimSideKey *CanimSideKeyInit(CanimSideKey *k) {
    CanimKeyInit(k);
    k->m_polys = 0;
    return k;
}

CanimSide *CanimSideInit(CanimSide *o) {
    CanimBaseInit(o);
    CANIM_VTABLE(o) = &gCanimSideVtable;
    o->m_id = 1;
    o->m_model = -1;
    o->m_keys = 0;
    o->m_prims = 0;
    return o;
}

void CanimSideDelete(CanimSide *o, int f) {
    CANIM_VTABLE(o) = &gCanimSideVtable;
    if (o->m_prims) {
        delete[] o->m_prims;
        o->m_prims = 0;
    }
    CanimBaseDelete(o, f);
}

/* The step started: with a key, snapped to it, or its polygons' texture pages and CLUTs set
 * from the key's and their state kept; then the base's start. */
void CanimSideStart(CanimSide *o, int a, int b, int c, int d) {
    if (o->m_key) {
        if (c) {
            o->ApplyKey();
        } else {
            int i = o->m_count - 1;
            CanimPoly *poly = &o->m_polys[i];
            int *idx = &o->m_prims[i];
            u32 *c0 = poly->m_rgb;
            Prim50 *prims = PRIMS50(gModels->m_items[o->m_model]);
            CanimPoly *src = &((CanimSideKey *)o->m_key)->m_polys[i];

            do {
                Prim50 *p = &prims[*idx];
                int k;

                p->m_12 = src->m_tpage;
                p->m_0E = src->m_clut;
                func_80015E04(p);
                if ((p->m_18 & 0x20004) == 0x20000) {
                    *c0 &= 0xFF000000;
                    *c0 |= (u32)p->m_08 & 0xFFFFFF;
                }
                k = (p->m_18 & 0x18000000) >> 27;
                do {
                    u8 *ca, *cb;

                    if ((p->m_18 & 0x20004) == 0x20004) {
                        ((u32 *)poly)[k + 2] &= 0xFF000000;
                        ((u32 *)poly)[k + 2] |= p->m_08[k] & 0xFFFFFF;
                    }
                    cb = &poly->m_u[k];
                    ca = cb;
                    cb += 4;
                    switch (k) {
                    case 0:
                        *ca = p->m_0C;
                        *cb = p->m_0D;
                        break;
                    case 1:
                        *ca = p->m_10;
                        *cb = p->m_11;
                        break;
                    case 2:
                        *ca = p->m_14;
                        *cb = p->m_15;
                        break;
                    case 3:
                        *ca = p->m_16;
                        *cb = p->m_17;
                        break;
                    }
                } while (--k >= 0);
                src--;
                c0 -= 9;
                poly--;
                idx--;
            } while (--i >= 0);
        }
    }
    CanimBaseStart(o, a, b, c, d);
}

void CanimSideApplyKey(CanimSide *o) {
    if (o->m_key) {
        int i = o->m_count - 1;
        CanimPoly *dst = &o->m_polys[i];
        CanimPoly *poly = &((CanimSideKey *)o->m_key)->m_polys[i];
        Prim50 *prims = PRIMS50(gModels->m_items[o->m_model]);
        int *idx = &o->m_prims[i];

        do {
            Prim50 *p;
            u32 f;
            int k;

            *dst = *poly;
            p = &prims[*idx];
            f = p->m_18;
            if ((f & 0x20004) == 0x20000) {
                p->m_08 = (u32 *)((u32)p->m_08 & 0xFF000000);
                p->m_08 = (u32 *)((u32)p->m_08 | (poly->m_rgb[0] & 0xFFFFFF));
            }
            k = (f & 0x18000000) >> 27;
            do {
                u8 a, b;

                if ((p->m_18 & 0x20004) == 0x20004) {
                    p->m_08[k] &= 0xFF000000;
                    p->m_08[k] |= ((u32 *)poly)[k + 2] & 0xFFFFFF;
                }
                a = poly->m_u[k];
                b = poly->m_v[k];
                switch (k) {
                case 0:
                    p->m_0C = a;
                    p->m_0D = b;
                    break;
                case 1:
                    p->m_10 = a;
                    p->m_11 = b;
                    break;
                case 2:
                    p->m_14 = a;
                    p->m_15 = b;
                    break;
                case 3:
                    p->m_16 = a;
                    p->m_17 = b;
                    break;
                }
            } while (--k >= 0);
            dst--;
            poly--;
            idx--;
        } while (--i >= 0);
    }
}

/* Its polygons given its model's primitives' colours and UVs (CanimSideSetPrims the other
 * way round): the step's start kept. */
void CanimSideKeepState(CanimSide *o) {
    int i = o->m_count - 1;
    CanimPoly *poly = &o->m_polys[i];
    Prim50 *prims = PRIMS50(gModels->m_items[o->m_model]);
    int *idx = &o->m_prims[i];
    u32 *c0 = poly->m_rgb;

    do {
        Prim50 *p = &prims[*idx];
        int k;

        if ((p->m_18 & 0x20004) == 0x20000) {
            *c0 &= 0xFF000000;
            *c0 |= (u32)p->m_08 & 0xFFFFFF;
        }
        k = (p->m_18 & 0x18000000) >> 27;
        do {
            u8 *ca, *cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                ((u32 *)poly)[k + 2] &= 0xFF000000;
                ((u32 *)poly)[k + 2] |= p->m_08[k] & 0xFFFFFF;
            }
            // k + poly, then + 4: the original adds the index first (poly->m_v + k gives poly + k
            // shared with ca, then + 4 in another order).
            cb = &((u8 *)k)[(int)poly];
            cb += 4;
            ca = &poly->m_u[k];
            switch (k) {
            case 0:
                *cb = p->m_0C;
                *ca = p->m_0D;
                break;
            case 1:
                *cb = p->m_10;
                *ca = p->m_11;
                break;
            case 2:
                *cb = p->m_14;
                *ca = p->m_15;
                break;
            case 3:
                *cb = p->m_16;
                *ca = p->m_17;
                break;
            }
        } while (--k >= 0);
        c0 -= 9;
        poly--;
        idx--;
    } while (--i >= 0);
}

/* The model's primitives given the key's polygons' colours and UVs. */
int CanimSideSetPrims(CanimSide *o, CanimSideKey *s, int *m) {
    int i = o->m_count - 1;
    CanimPoly *a = &s->m_polys[i];
    int *idx = &o->m_prims[i];
    Prim50 *prims = PRIMS50(m);

    do {
        Prim50 *p = &prims[*idx];
        int k;

        if ((p->m_18 & 0x20004) == 0x20000) {
            *(u32 *)&p->m_08 &= 0xFF000000;
            *(u32 *)&p->m_08 |= a->m_rgb[0] & 0xFFFFFF;
        }
        k = (p->m_18 & 0x18000000) >> 27;
        do {
            u8 ca, cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                p->m_08[k] &= 0xFF000000;
                p->m_08[k] |= ((u32 *)a)[k + 2] & 0xFFFFFF;
            }
            ca = a->m_u[k];
            cb = a->m_v[k];
            switch (k) {
            case 0:
                p->m_0C = ca;
                p->m_0D = cb;
                break;
            case 1:
                p->m_10 = ca;
                p->m_11 = cb;
                break;
            case 2:
                p->m_14 = ca;
                p->m_15 = cb;
                break;
            case 3:
                p->m_16 = ca;
                p->m_17 = cb;
                break;
            }
        } while (--k >= 0);
        a--;
        idx--;
    } while (--i >= 0);
    return 1;
}

/* The model's primitives given the colours between the key's polygons and its own, by its
 * progress. */
// Each colour is b + (a - b) * t / 0x10000 written out, b's read first: an inline taking a and b
// evaluates a's address first, and the loop's pointers into b then come after a's. The corners'
// colours go through their words' addresses (((u8 *)&a->m_rgb[k])[j]), which keeps a + k * 4 + 8
// for the first byte and a + k * 4 for the others, as the original. b is declared and stepped
// before a, which gives its pointers the original's registers.
int CanimSideBlendPrims(CanimSide *o, CanimSideKey *s, int *m) {
    int i = o->m_count - 1;
    CanimPoly *b = &o->m_polys[i];
    CanimPoly *a = &s->m_polys[i];
    int *idx = &o->m_prims[i];
    Prim50 *prims = PRIMS50(m);

    do {
        Prim50 *p = &prims[*idx];
        u32 f;
        int k;
        int c = a->m_tpage; // stored as read (the original's sh of the loaded byte)

        if (c == 0x40) {
            p->m_12 = c;
            func_80015E04(p);
        }
        f = p->m_18;
        if ((f & 0x20004) == 0x20000) {
            p->m_08c[0] =
                b->m_rgbc[0][0] + (a->m_rgbc[0][0] - b->m_rgbc[0][0]) * o->m_progress / 0x10000;
            p->m_08c[1] =
                b->m_rgbc[0][1] + (a->m_rgbc[0][1] - b->m_rgbc[0][1]) * o->m_progress / 0x10000;
            p->m_08c[2] =
                b->m_rgbc[0][2] + (a->m_rgbc[0][2] - b->m_rgbc[0][2]) * o->m_progress / 0x10000;
        }
        k = (f & 0x18000000) >> 27;
        do {
            u8 ca, cb;

            if ((p->m_18 & 0x20004) == 0x20004) {
                ((u8 *)&p->m_08[k])[0] =
                    ((u8 *)&b->m_rgb[k])[0] +
                    (((u8 *)&a->m_rgb[k])[0] - ((u8 *)&b->m_rgb[k])[0]) * o->m_progress / 0x10000;
                ((u8 *)&p->m_08[k])[1] =
                    ((u8 *)&b->m_rgb[k])[1] +
                    (((u8 *)&a->m_rgb[k])[1] - ((u8 *)&b->m_rgb[k])[1]) * o->m_progress / 0x10000;
                ((u8 *)&p->m_08[k])[2] =
                    ((u8 *)&b->m_rgb[k])[2] +
                    (((u8 *)&a->m_rgb[k])[2] - ((u8 *)&b->m_rgb[k])[2]) * o->m_progress / 0x10000;
            }
            ca = b->m_u[k] + (a->m_u[k] - b->m_u[k]) * o->m_progress / 0x10000;
            cb = b->m_v[k] + (a->m_v[k] - b->m_v[k]) * o->m_progress / 0x10000;
            switch (k) {
            case 0:
                p->m_0C = ca;
                p->m_0D = cb;
                break;
            case 1:
                p->m_10 = ca;
                p->m_11 = cb;
                break;
            case 2:
                p->m_14 = ca;
                p->m_15 = cb;
                break;
            case 3:
                p->m_16 = ca;
                p->m_17 = cb;
                break;
            }
        } while (--k >= 0);
        b--;
        a--;
        idx--;
    } while (--i >= 0);
    return 1;
}
