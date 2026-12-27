#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/cobjet.h"
#include "langimg/canim.h"
#include "langimg/ui.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "stdarg.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"

void VecMulToV(Vector3 *d, Vector3 *s, int k) __asm__("VecMulTo");

void VecNegToV(Vector3 *d, Vector3 *s) __asm__("VecNegTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void SVecSubToV(SVECTOR *d, SVECTOR *a, SVECTOR *b) __asm__("SVecSubTo");

/* (docs/matching/issue-52-langimg-chunk51.md) */

extern "C" {
// This chunk's copy of anim.h's PosFromVec, an SVECTOR set from a Vector3 (docs/decomp.md,
// "Renaming")
void PosFromVec_51(SVECTOR *d, Vector3 *s);

// An object with an animation channel at 0x160
struct C51 {
    MATRIX m_00; // its matrix
    MATRIX m_20; // its inverse
    MATRIX m_40, m_60, m_80;
    u8 m_A0[0x40];
    Vector3 m_E0, m_EC, m_F8, m_104, m_110;
    u8 m_11C[0xC];
    Vector3 m_128;
    int m_134, m_138, m_13C;
    int m_140;
    int m_144;
    int m_148, m_14C;
    int m_150, m_154, m_158, m_15C;
    u8 m_160[0x1C];
    int m_17C, m_180, m_184, m_188, m_18C, m_190;
};

// Something with two matrices at 0xA0

void *__builtin_new(unsigned int n);
void __builtin_delete(void *p);
void func_80088FD4(void *p);
void func_80088A08(void *p, int a, int b);
void func_8006BB70(void *p);
// A model point (8 bytes): CanimVertex moves them
struct Pt51 {
    short m_00[4];
};
struct Shape51 {
    u8 m_00[0x18];
    Pt51 *m_18;
};
struct Mdl51 {
    u8 m_00[4];
    Shape51 *m_04;
};
// A model's points
#define POINTS51(m) (((Mdl51 *)(m))->m_04->m_18)
// SVecAddTo returns its destination, but CanimVertexApplyKey and CanimVertexUpdate were built against a
// void declaration (with the pointer return, CanimVertexUpdate's first copy loads x and y into $v0 and
// $v1 the other way round)
void SVecAddToV(SVECTOR *d, SVECTOR *a, SVECTOR *b) __asm__("SVecAddTo");
void func_80078280(C51 *o);
void func_80078458(C51 *o, Vector3 *at);
void func_8006BB9C(void *c, int a);
void func_800783A8(C51 *o, int *src, int *t1, int *t2, int i);
void func_800788D8(Camera *o);

C51 *func_80078244(C51 *o);
int func_80078B78(void);
int func_80078B90(void);
int func_80078B98(void);
int func_80078C6C(Display *o);
extern int D_800C8870;
void __builtin_vec_delete(void *p);
void *malloc(unsigned int n);

int func_80088F34(void *p);
void func_80087A58(void *p, int a, int b, int c, int e, int f, int g, int h, int i, va_list ap);
void func_80087A14(void *p, int a);
void func_800879D4(void *p);

void func_80078C78(Display *o, int a, int b, int c, int e, int f, int g, int h, int i, ...);
Display *DisplayInit(void *p);
}

int CanimSideUpdate(CanimSide *o) {
    int r = 0;

    if (CanimBaseUpdate(o)) {
        CanimSideKey *a = (CanimSideKey *)o->m_nextKey;
        CanimSideKey *b = (CanimSideKey *)o->m_endKey;

        if (a || b) {
            int *t = gModels->m_items[o->m_model];

            if (!a) {
                a = b;
            }
            if (o->m_duration <= 0) {
                r = CanimSideSetPrims(o, a, t);
            } else {
                r = CanimSideBlendPrims(o, a, t);
            }
        }
    }
    return r;
}

CanimSideKey *CanimSideNewKey(void) {
    return CanimSideKeyInit((CanimSideKey *)__builtin_new(0x18));
}

CanimVertexKey *CanimVertexKeyInit(CanimVertexKey *k) {
    CanimKeyInit(k);
    k->m_points = 0;
    return k;
}

CanimVertex *CanimVertexInit(CanimVertex *o) {
    CanimBaseInit(o);
    CANIM_VTABLE(o) = &gCanimVertexVtable;
    CanimVertexClear(o);
    return o;
}

void CanimVertexClear(CanimVertex *o) {
    o->m_id = 2;
    o->m_model = -1;
    o->m_keys = 0;
    o->m_points = 0;
    o->m_count = 0;
    o->m_offset = 0;
}

void CanimVertexDelete(CanimVertex *o, int flags) {
    CANIM_VTABLE(o) = &gCanimVertexVtable;
    if (o->m_points) {
        __builtin_vec_delete(o->m_points);
        o->m_points = 0;
    }
    CanimBaseDelete(o, flags);
}

/* The step started: with a key, snapped to it, or its points kept (as CanimVertexKeepState);
 * then the base's start. */
void CanimVertexStart(CanimVertex *o, int a, int b, int c, int d) {
    if (o->m_key) {
        if (c) {
            o->ApplyKey();
        } else {
            SVECTOR r;
            SVECTOR *pr = &r;
            int i = o->m_count - 1;
            int *idx = &o->m_points[i];
            SVECTOR *out = &o->m_start[i];
            Pt51 *pts = POINTS51(gModels->m_items[o->m_model]);

            do {
                int k = *idx--;

                out--;
                SVecSubToV(&r, (SVECTOR *)&pts[k], &o->m_offset[k]);
                {
                    short x = r.vx;
                    short y = pr->vy;
                    short z = pr->vz;

                    out[1].vx = x;
                    out[1].vy = y;
                    out[1].vz = z;
                }
            } while (--i >= 0);
        }
    }
    CanimBaseStart(o, a, b, c, d);
}

/* At its key at once: each point, from the last, the key's point moved by its offset
 * (SVecAddTo) into the model's points, and the key's point kept as the step's start. */
void CanimVertexApplyKey(CanimVertex *o) {
    if (o->m_key) {
        SVECTOR a;
        SVECTOR *pa = &a;
        int i = o->m_count - 1;
        SVECTOR *from = &((CanimVertexKey *)o->m_key)->m_points[i];
        SVECTOR *out = &o->m_start[i];
        int *idx = &o->m_points[i];
        SVECTOR *pts = (SVECTOR *)POINTS51(gModels->m_items[o->m_model]);

        do {
            int k = *idx--;

            SVecAddToV(&a, &o->m_offset[k], from--);
            out--;
            {
                short x = a.vx;
                short y = pa->vy;
                short z = pa->vz;

                pts[k].vx = x;
                pts[k].vy = y;
                pts[k].vz = z;
            }
            {
                short x = from[1].vx;
                short y = from[1].vy;
                short z = from[1].vz;

                out[1].vx = x;
                out[1].vy = y;
                out[1].vz = z;
            }
        } while (--i >= 0);
    }
}

/* Its points kept as the step's start: each, from the last, its model point (by its index) less
 * its offset (SVecSubTo). */
void CanimVertexKeepState(CanimVertex *o) {
    SVECTOR r;
    SVECTOR *pr = &r;
    int i = o->m_count - 1;
    int *idx = &o->m_points[i];
    SVECTOR *out = &o->m_start[i];
    Pt51 *pts = POINTS51(gModels->m_items[o->m_model]);

    do {
        int k = *idx--;

        out--;
        SVecSubToV(&r, (SVECTOR *)&pts[k], &o->m_offset[k]);
        {
            short x = r.vx;
            short y = pr->vy;
            short z = pr->vz;

            out[1].vx = x;
            out[1].vy = y;
            out[1].vz = z;
        }
    } while (--i >= 0);
}

/* The model's points set from the key's (with a duration, m_progress of the way from the
 * step's start); 1 if they were set. */
int CanimVertexUpdate(CanimVertex *o) {
    int r = 0;

    if (CanimBaseUpdate(o)) {
        CanimVertexKey *sa = (CanimVertexKey *)o->m_nextKey;
        CanimVertexKey *sb = (CanimVertexKey *)o->m_endKey;

        if (sa || sb) {
            CanimVertexKey *src = sa ? sa : sb;

            if (o->m_duration <= 0) {
                SVECTOR a;
                SVECTOR *pa = &a;
                int i = o->m_count - 1;
                SVECTOR *from = &src->m_points[i];
                SVECTOR *pts = (SVECTOR *)POINTS51(gModels->m_items[o->m_model]);
                int *idx = &o->m_points[i];

                do {
                    int k = *idx--;

                    SVecAddToV(&a, &o->m_offset[k], from--);
                    {
                        short x = a.vx;
                        short y = pa->vy;
                        short z = pa->vz;

                        pts[k].vx = x;
                        pts[k].vy = y;
                        pts[k].vz = z;
                    }
                } while (--i >= 0);
                r = 1;
            } else {
                SVECTOR a;
                Vector3 w, v;
                SVECTOR *pa = &a;
                Vector3 *pw = &w;
                int i = o->m_count - 1;
                SVECTOR *from = &src->m_points[i];
                SVECTOR *off = &o->m_start[i];
                SVECTOR *pts = (SVECTOR *)POINTS51(gModels->m_items[o->m_model]);
                int *idx = &o->m_points[i];

                do {
                    int k = *idx--;
                    SVECTOR *d;

                    SVecSubToV(&a, (SVECTOR *)from, (SVECTOR *)off);
                    {
                        int y = pa->vy;
                        int x = a.vx;
                        int z;

                        v.vx = x;
                        z = pa->vz;
                        v.vy = y;
                        w.vx = x;
                        w.vy = y;
                        v.vz = z;
                        w.vz = z;
                    }
                    VecMulToV(&v, pw, o->m_progress);
                    from--;
                    {
                        int x = v.vx;
                        int y = v.vy;
                        int z = v.vz;

                        w.vx = x;
                        w.vy = y;
                        w.vz = z;
                    }
                    VecShr(pw, 16);
                    d = &pts[k];
                    SVecAddToV(pa, &o->m_offset[k], off);
                    off--;
                    {
                        short x = a.vx;
                        short y = pa->vy;
                        short z = pa->vz;

                        d->vx = x;
                        d->vy = y;
                        d->vz = z;
                    }
                    PosFromVec_51(pa, (Vector3 *)pw);
                    SVecAdd(d, pa);
                } while (--i >= 0);
                r = 1;
            }
        }
    }
    return r;
}

CanimVertexKey *CanimVertexNewKey(void) {
    return CanimVertexKeyInit((CanimVertexKey *)__builtin_new(0x18));
}

void PosFromVec_51(SVECTOR *d, Vector3 *s) {
    short x = s->vx;
    short y = s->vy;
    short z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

extern "C" {
extern u8 D_800C885C;                         // the text's mode
extern u8 D_800C885D;                         // its brightness
extern u8 D_800C8860, D_800C8861, D_800C8862; // its colour's bytes
int func_80077BE4(UiTexture *t, int align, int x, int y);
int func_80077EE0(UiTexture *t, int align, int x, int y, int sx, int sy, int scaled);
}

// A sprite of texture t at (x, y), placed by align (0x10/0x20 centred/right, 0x100/0x200
// middle/bottom), drawn in the text's mode and colour, then its texture page
int func_80077BE4(UiTexture *t, int align, int x, int y) {
    int w = t->u1 - t->u0 + 1;
    int h = t->v2 - t->v0 + 1;
    u_long *p;

    switch (align & 0xF0) {
    case 0x10:
        x -= w / 2;
        break;
    case 0x20:
        x -= w;
        break;
    }
    switch (align & 0xF00) {
    case 0x100:
        y -= h / 2;
        break;
    case 0x200:
        y -= h;
        break;
    }
    p = (u_long *)gPacketNext;
    p[0] = 0x04000000;
    if (D_800C885C & 8) {
        if (D_800C885C & 4) {
            p[1] = 0x66000000 | (D_800C8862 << 16) | (D_800C8861 << 8) | D_800C8860;
        } else {
            p[1] = 0x64000000 | (D_800C8862 << 16) | (D_800C8861 << 8) | D_800C8860;
        }
    } else if (D_800C885C & 4) {
        int b = D_800C885D;

        p[1] = 0x66000000 | (b << 16) | (b << 8) | b;
    } else {
        switch (D_800C885C & 3) {
        case 0: {
            int b = D_800C885D;

            p[1] = 0x64000000 | (b << 16) | (b << 8) | b;
            break;
        }
        case 1:
            p[1] = D_800C885D | 0x64000000;
            break;
        case 2:
            p[1] = (D_800C885D << 8) | 0x64000000;
            break;
        case 3:
            p[1] = (D_800C885D << 16) | 0x64000000;
            break;
        }
    }
    {
        u16 uv = *(u16 *)&t->u0;
        u16 c = t->clut;

        p[4] = XY(w, h);
        p[2] = XY(x, y);
        p[3] = uv | (c << 16);
    }
    {
        int z = 1;

        if (z >= gOtBuffer->m_len) {
            z = gOtBuffer->m_len - 1;
        }

        ADD_PRIM_E(gOt + z, gPacketNext);
    }
    gPacketNext += 0x14;
    {
        u16 *tp = &t->tpage;

        *tp &= ~0x60;
        *tp |= (D_800C885C & 3) << 5;
    }
    {
        u_long *q = (u_long *)gPacketNext;

        q[0] = 0x01000000;
        q[1] = (t->tpage & 0x1FF) | 0xE1000200;
    }
    {
        int z = 1;

        if (z >= gOtBuffer->m_len) {
            z = gOtBuffer->m_len - 1;
        }

        ADD_PRIM_E(gOt + z, gPacketNext);
    }
    gPacketNext += 8;
    return 1;
}

// A sprite of texture t at (x, y), its size scaled by sx and sy (4.12; their
// inverse when scaled), placed by align (0x10/0x20 centred/right, 0x100/0x200
// middle/bottom), drawn in the text's mode and colour
// (The texture's fourth UV pair is read at 0xA, not UiTexture's 0xC.)
int func_80077EE0(UiTexture *t, int align, int x, int y, int sx, int sy, int scaled) {
    int w, h, x1;
    u_long *p;

    if (scaled) {
        if (!sx) {
            sx = 1;
        }
        if (!sy) {
            sy = 1;
        }
        w = ((t->u1 - t->u0 + 1) << 12) / sx;
        h = ((t->v2 - t->v0 + 1) << 12) / sy;
    } else {
        w = (t->u1 - t->u0 + 1) * sx / 4096;
        h = (t->v2 - t->v0 + 1) * sy / 4096;
    }
    switch (align & 0xF0) {
    case 0x10:
        x -= w / 2;
        break;
    case 0x20:
        x -= w;
        break;
    }
    switch (align & 0xF00) {
    case 0x100:
        y -= h / 2;
        break;
    case 0x200:
        y -= h;
        break;
    }
    t->tpage &= ~0x60;
    t->tpage |= (D_800C885C & 3) << 5;
    p = (u_long *)gPacketNext;
    p[0] = 0x09000000;
    if (D_800C885C & 8) {
        if (D_800C885C & 4) {
            p[1] = 0x66000000 | (D_800C8862 << 16) | (D_800C8861 << 8) | D_800C8860;
        } else {
            p[1] = 0x64000000 | (D_800C8862 << 16) | (D_800C8861 << 8) | D_800C8860;
        }
    } else if (D_800C885C & 4) {
        int b = D_800C885D;

        p[1] = 0x2E000000 | (b << 16) | (b << 8) | b;
    } else {
        switch (D_800C885C & 3) {
        case 0: {
            int b = D_800C885D;

            p[1] = 0x2C000000 | (b << 16) | (b << 8) | b;
            break;
        }
        case 1:
            p[1] = D_800C885D | 0x2C000000;
            break;
        case 2:
            p[1] = (D_800C885D << 8) | 0x2C000000;
            break;
        case 3:
            p[1] = (D_800C885D << 16) | 0x2C000000;
            break;
        }
    }
    p[3] = *(u16 *)&t->u0 | (t->clut << 16);
    p[5] = *(u16 *)&t->u1 | (t->tpage << 16);
    p[7] = *(u16 *)&t->u2;
    x1 = x + w - 1;
    {
        u16 uv3 = *(u16 *)((u8 *)t + 0xA);

        p[2] = XY(x, y);
        p[4] = XY(x1, y);
        p[6] = XY(x, y + h - 1);
        p[8] = XY(x1, y + h - 1);
        p[9] = uv3;
    }
    {
        int z = 1;

        if (z >= gOtBuffer->m_len) {
            z = gOtBuffer->m_len - 1;
        }

        ADD_PRIM_E(gOt + z, gPacketNext);
    }
    gPacketNext += 0x28;
    return 1;
}

C51 *func_80078244(C51 *o) {
    func_8006BB70(o->m_160);
    func_80078280(o);
    o->m_154 = 3;
    return o;
}

// The identity, rows from the diagonal out (chunk_48's)
static inline void IdentMat51(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[1][1] = 0x1000;
    m->m[2][2] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

static inline void ZeroVec51(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

static inline void SetVec51(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* An object's defaults: its matrix the identity, its vectors cleared, its settings set and
 * its channel at 0x160 reset. */
void func_80078280(C51 *o) {
    IdentMat51(&o->m_00);
    ZeroVec51(&o->m_F8);
    ZeroVec51(&o->m_E0);
    ZeroVec51(&o->m_EC);
    ZeroVec51(&o->m_104);
    ZeroVec51(&o->m_110);
    ZeroVec51(&o->m_128);
    SetVec51((Vector3 *)&o->m_148, 0, 0, 0x7000);
    o->m_134 = 0x1000;
    o->m_138 = 0x1000;
    o->m_17C = 0x2000;
    o->m_184 = 0x32;
    o->m_140 = 0;
    o->m_144 = 0;
    o->m_188 = 3;
    o->m_180 = 0x28000;
    o->m_18C = 2;
    o->m_190 = 0x1800;
    o->m_158 = 0;
    o->m_15C = 0;
    func_8006BB9C(o->m_160, 0);
    o->m_13C = 0;
}

/* A motion set from a table entry (src) and two per-step tables at step i; its channel reset. */
void func_800783A8(C51 *o, int *src, int *t1, int *t2, int i) {
    int e;

    o->m_17C = src[0];
    o->m_180 = src[1];
    o->m_184 = src[2];
    o->m_188 = src[3];
    o->m_18C = src[4];
    o->m_190 = src[5];
    o->m_150 = src[6];
    // src[9] read before i is stored (the permuter's find): GCC otherwise loads i, the stack
    // argument, first
    e = src[9];
    o->m_154 = i;
    o->m_140 = e;
    o->m_190 = t1[i];
    o->m_150 = -t2[i];
    o->m_158 = 0;
    o->m_15C = 0;
    func_8006BB9C(o->m_160, 0);
}

/* The object's matrix turned to face a point: the direction from its position at 0xF8,
 * normalised, gives the turn about y (from x and z) and the tilt (y); the translation cleared. */
void func_80078458(C51 *o, Vector3 *at) {
    Vector3 d;
    int l;

    VecSubTo(&d, at, (Vector3 *)&o->m_F8);
    VecNormalize(&d);
    l = MathSqrt(d.vx * d.vx + d.vz * d.vz);
    if (l) {
        int a = (-d.vx << 12) / l;
        int c = (d.vz << 12) / l;
        int y = d.vy;

        o->m_00.m[0][0] = c;
        o->m_00.m[1][0] = y * a / 4096;
        o->m_00.m[2][0] = -(l * a) / 4096;
        o->m_00.m[0][1] = 0;
        o->m_00.m[1][1] = l;
        o->m_00.m[2][1] = y;
        o->m_00.m[0][2] = a;
        o->m_00.m[1][2] = -(y * c) / 4096;
        o->m_00.m[2][2] = l * c / 4096;
        o->m_00.t[0] = o->m_00.t[1] = o->m_00.t[2] = 0;
    }
}

// What func_8007857C scales by: its 0x40
struct Lens51 {
    u8 m_00[0x40];
    int m_40;
};
extern "C" {
extern MATRIX *D_800C8868; // the view matrix in use
void func_8007857C(C51 *o);
}

// The matrix's translation set from v (its fields read first)
static inline void SetTrans51(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

/* The object's view matrices: 0x20 its matrix inverted; 0x40 its matrix with the position
 * turned and negated as translation, its second row scaled by the lens at 0x13C and negated
 * (made the one in use); 0x60 that with the position as translation; 0x80 the inverse with its
 * second column scaled the other way and negated, the position as translation. */
void func_8007857C(C51 *o) {
    {
        MATRIX inv;

        MatInverse(&inv, &o->m_00);
        o->m_20 = inv;
    }
    o->m_40 = o->m_00;
    {
        Vector3 v, w;

        SetTrans51(&o->m_40, &o->m_F8);
        VecRotate(&o->m_40, (Vector3 *)o->m_40.t, &v);
        VecNegToV(&w, &v);
        SetTrans51(&o->m_40, &w);
        v.vx = w.vx;
        v.vy = w.vy;
        v.vz = w.vz;
    }
    if (o->m_13C) {
        Lens51 *l = (Lens51 *)o->m_13C;
        MATRIX *m = &o->m_40;

        m->m[1][0] = MULSHIFT((int)m->m[1][0], l->m_40, 12);
        m->m[1][1] = MULSHIFT((int)m->m[1][1], l->m_40, 12);
        m->m[1][2] = MULSHIFT((int)m->m[1][2], l->m_40, 12);
        m->t[1] = MULSHIFT(m->t[1], l->m_40, 12);
    }
    o->m_40.m[1][0] = -o->m_40.m[1][0];
    o->m_40.m[1][1] = -o->m_40.m[1][1];
    o->m_40.m[1][2] = -o->m_40.m[1][2];
    o->m_40.t[1] = -o->m_40.t[1];
    o->m_60 = o->m_40;
    SetTrans51(&o->m_60, &o->m_F8);
    o->m_80 = o->m_20;
    {
        MATRIX *m = &o->m_80;

        if (o->m_13C) {
            Lens51 *l = (Lens51 *)o->m_13C;

            m->m[0][1] = MathShlDiv(m->m[0][1], 12, l->m_40);
            m->m[1][1] = MathShlDiv(m->m[1][1], 12, l->m_40);
            m->m[2][1] = MathShlDiv(m->m[2][1], 12, l->m_40);
        }
        o->m_80.m[0][1] = -o->m_80.m[0][1];
        o->m_80.m[1][1] = -o->m_80.m[1][1];
        o->m_80.m[2][1] = -o->m_80.m[2][1];
        SetTrans51(m, &o->m_F8);
        D_800C8868 = &o->m_40;
    }
}

/* Two matrices; the second transposed. */
void func_800788D8(Camera *o) {
    MATRIX m;
    MATRIX *p;
    short t;

    MatLookAlong(&m, &o->m_00);
    o->m_A0 = m;
    MatRotationY(&m, &o->m_00);
    o->m_C0 = m;
    p = &o->m_C0;
    t = p->m[0][1];
    p->m[0][1] = p->m[1][0];
    p->m[1][0] = t;
    t = p->m[0][2];
    p->m[0][2] = p->m[2][0];
    p->m[2][0] = t;
    t = p->m[1][2];
    p->m[1][2] = p->m[2][1];
    p->m[2][1] = t;
}

Display *DisplayBaseInit(Display *o) {
    o->m_vt = gDisplayBaseVtable;
    o->m_2C = 0x800;
    func_800879D4(&o->m_screens);
    o->m_1C = 0;
    o->m_18 = 0;
    o->m_08 = 0;
    o->m_0C = 0;
    o->m_10 = 0;
    o->m_14 = 0;
    o->m_00 = 0;
    o->m_04 = 0;
    o->m_packets = 0;
    o->m_packetsSize = 0;
    o->m_20 = 0;
    D_800C8870 = 0;
    return o;
}

void DisplayBaseDelete(Display *o, int flags) {
    o->m_vt = gDisplayBaseVtable;
    DisplayBaseClose(o);
    func_80087A14(&o->m_screens, 2);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

int DisplayBaseSetup(Display *o, int a, int b, int c, int d) {
    o->m_0C = b;
    o->m_10 = c;
    o->m_18 = a;
    o->m_14 = d;
    func_80088A08(&o->m_screens, b, c);
    return 1;
}

int DisplayBaseClose(Display *o) {
    if (o->m_packets) {
        free(o->m_packets);
        o->m_packets = 0;
    }
    return 1;
}

int DisplayBaseBeginFrame(Display *o) {
    int ok = PacketsSet(o->m_packets, o->m_packetsSize);
    int r = 0;

    if (ok) {
        r = func_80088F34(&o->m_screens) != 0;
    }
    return r;
}

void DisplayBaseEndFrame(Display *o) {
    func_80088FD4(&o->m_screens);
}

int func_80078B78(void) {
    return 0;
}

int DisplayBaseFlip(void) {
    return 0;
}

int DisplayBaseClear(void) {
    return 0;
}

int func_80078B90(void) {
    return 0;
}

int func_80078B98(void) {
    return 0;
}

/* A buffer of n bytes, if the capacity is smaller. */
int DisplayBaseAllocPackets(Display *o, int n) {
    int r = 0;

    if (o->m_2C < n) {
        void *m = malloc(n);

        if (m) {
            r = 1;
            if (o->m_packets) {
                free(o->m_packets);
                o->m_packets = 0;
            }
            o->m_packets = (u8 *)m;
            o->m_packetsSize = n;
        }
    }
    return r;
}

int DisplayBaseFreePackets(Display *o) {
    if (o->m_packets) {
        free(o->m_packets);
        o->m_packets = 0;
    }
    o->m_packetsSize = 0;
    return 1;
}

int func_80078C6C(Display *o) {
    o->m_04 = 0;
    return 1;
}

void func_80078C78(Display *o, int a, int b, int c, int e, int f, int g, int h, int i, ...) {
    va_list ap;

    va_start(ap, i);
    func_80087A58(&o->m_screens, a, b, c, e, f, g, h, i | 0x20, ap);
}

/* The screens laid out (ScreenListSetLayout). */
int DisplaySetLayout(Display *o, int force, int mode, va_list ap) {
    return ScreenListSetLayout(&o->m_screens, force, mode, ap);
}

/* Screen i of the list selected and made the one drawn to: gScreen and gCamera set, and the
 * GTE's offset (the screen's centre) and projection distance; 0 if there's none. i is passed
 * through in $a1 (vtable entry 14, DisplaySelectScreen, gets it). */
Screen *DisplayBaseSelectScreen(Display *o, int i) {
    Screen *s = 0;
    ScreenList *l = &o->m_screens;

    if (ScreenListSelect(l, i)) {
        Camera *c;
        int x;
        int y;

        s = l->m_items[l->m_cur];
        c = s->m_camera;
        gScreen = s;
        gCamera = c;
        x = (s->x << 16) + (s->w << 15) + 0x8000;
        y = (s->y << 16) + (s->h << 15) + 0x8000;
        GTE_CTC2(x, 24);
        GTE_CTC2(y, 25);
        ScreenUpdateLens(s);
        GTE_CTC2(s->m_lens.m_3C, 26);
    }
    return s;
}

DisplayHolder *DisplayHolderInit(DisplayHolder *g, int x, int y, int w, int h, int kind) {
    g->m_opening = 0;
    g->m_open = 0;
    g->m_x = x;
    g->m_y = y;
    g->m_w = w;
    g->m_display = 0;
    g->m_1C = 0;
    g->m_h = h;
    g->m_kind = kind;
    g->m_open = DisplayHolderOpen(g);
    return g;
}

/* The display made, for kind 6, and set up; deleted if that fails or it isn't
 * ready. */
int DisplayHolderOpen(DisplayHolder *g) {
    int r = 0;
    Display *o;

    g->m_opening = 1;
    if (g->m_kind == 6) {
        g->m_display = DisplayInit(__builtin_new(0x184));
    }
    o = g->m_display;
    if (o) {
        o->m_x = g->m_x;
        o->m_y = g->m_y;
        if (!((int (*)(void *, int, int, int, int))g->m_display->m_vt[2].m_func)(
                (char *)g->m_display + g->m_display->m_vt[2].m_delta, 0, g->m_w, g->m_h, 16) ||
            !g->m_display->m_1C) {
            if (g->m_display) {
                ((void (*)(void *, int))g->m_display->m_vt[1].m_func)(
                    (char *)g->m_display + g->m_display->m_vt[1].m_delta, 3);
                g->m_display = 0;
            }
        } else {
            r = 1;
        }
    }
    g->m_opening = 0;
    return r;
}

DisplayTable *DisplayTableInit(DisplayTable *t) {
    int i;

    for (i = 0; i >= 0; i--) {
        t->m_items[i] = 0;
    }
    return t;
}

void DisplayTableDelete(DisplayTable *t, int flags) {
    if (flags & 1) {
        __builtin_delete(t);
    }
}

/* x put in the first free slot; its index, or -1. */
int DisplayTableAdd(DisplayTable *t, DisplayHolder *x) {
    int i;

    if (x) {
        for (i = 0; i < 1; i++) {
            if (!t->m_items[i]) {
                t->m_items[i] = x;
                return i;
            }
        }
    }
    return -1;
}

/* x's index, or -1. */
int DisplayTableFind(DisplayTable *t, DisplayHolder *x) {
    int i;

    if (x) {
        for (i = 0; i < 1; i++) {
            if (t->m_items[i] == x) {
                return i;
            }
        }
    }
    return -1;
}

/* Holder i's display, or 0. */
Display *DisplayTableGetDisplay(DisplayTable *t, int i) {
    Display *v = 0;

    if (!i && t->m_items[0]) {
        v = t->m_items[0]->m_display;
    }
    return v;
}

DisplayHolder *DisplayTableGet(DisplayTable *t, int i) {
    DisplayHolder *v = 0;

    if (!i) {
        v = t->m_items[0];
    }
    return v;
}

void DisplayTableStaticFini(void) {
    if (--gDisplayTableRefs == 0) {
        DisplayTableDelete(&gDisplayTable, 2);
    }
}

void DisplayTableStaticInit(void) {
    if (++gDisplayTableRefs == 1) {
        DisplayTableInit(&gDisplayTable);
    }
}

/* The subclass's constructor as C++, the one function of the game with an exception
 * cleanup: the chunk is built with -fexceptions (its other functions come out the same), so
 * a throw from the settings' call destroys the base again (_._4A51c, DisplayBaseDelete) and
 * rethrows (__throw, func_800A63D4); terminate (func_800A63DC) if that throws. The table
 * of the two regions is the 8 words at the start of .text (text_table); the frame info
 * GCC adds is dropped (maspsx_plus.py --no-frame-info). The names GCC calls them by are
 * second names for the game's. */
SECOND_NAME("_._4A51c", "DisplayBaseDelete");
SECOND_NAME("__throw", "func_800A63D4");
SECOND_NAME("terminate__Fv", "func_800A63DC");
struct A51c {
    Display m_a;

    A51c() asm("DisplayBaseInit");
    ~A51c();
};
struct F51c : A51c {
    F51c() asm("DisplayInit");
};
// As C++ (a C function can't throw, so no cleanup would be kept)
void Settings51(F51c *o) asm("DisplayDefaults");

F51c::F51c() {
    m_a.m_vt = gDisplayVtable;
    Settings51(this);
}

void DisplayDelete(Display *o, int flags) {
    o->m_vt = gDisplayVtable;
    DisplayClose(o);
    DisplayBaseDelete(o, flags);
}

/* The settings' defaults. The constants go through one variable: the
 * original loads each just before its store, in the same register. */
void DisplayDefaults(Display *o) {
    int v;

    v = 6;
    o->m_08 = v;
    v = 14;
    o->m_y = v;
    v = 1;
    o->m_17C = v;
    o->m_front = 0;
    o->m_x = 0;
    o->m_bg[0] = 0;
    o->m_bg[1] = 0;
    o->m_bg[2] = 0;
    o->m_168 = 0;
    o->m_hook = 0;
    o->m_frameLen = 0;
    o->m_vsync = 0;
    o->m_drawTime = 0;
    v = 2;
    o->m_wait = v;
    o->m_180 = 0;
}

/* The display set up for w by h: two drawing and two display buffers, one
 * above the other up to 256 lines high, in the same place above that
 * (interlaced, 0x15C set). */
int DisplaySetup(Display *o, int a, int w, int h, int e) {
    int r = DisplayBaseSetup((Display *)o, a, w, h, e);

    ResetGraph(3);
    SetGraphDebug(0);
    DisplaySetCallbacks(o);
    if (h <= 256) {
        SetDefDrawEnv(&o->m_draw[0], 0, 0, w, h);
        SetDefDrawEnv(&o->m_draw[1], 0, 256, w, h);
        SetDefDispEnv(&o->m_disp[0], 0, 256, w, h);
        SetDefDispEnv(&o->m_disp[1], 0, 0, w, h);
        o->m_front = 0;
    } else {
        SetDefDrawEnv(&o->m_draw[0], 0, 0, w, h);
        SetDefDrawEnv(&o->m_draw[1], 0, 0, w, h);
        SetDefDispEnv(&o->m_disp[0], 0, 0, w, h);
        SetDefDispEnv(&o->m_disp[1], 0, 0, w, h);
        o->m_front = 1;
    }
    SetVideoMode(1);
    o->m_disp[1].screen.w = 256;
    o->m_disp[0].screen.w = 256;
    o->m_disp[1].screen.h = 256;
    o->m_disp[0].screen.h = 256;
    DisplayApplySettings(o);
    o->m_1C = r;
    return r;
}

INCLUDE_RODATA("asm/langimg/nonmatchings/chunk_51", gDisplayVtable);

/* The animations' file's data (0x800C873C): the animation table and the
 * object animated, then the vtables of its classes, CanimBase (chunk_49b),
 * CanimMoveCamera, CanimMove, CanimSide (chunk_50) and CanimVertex, whose
 * code starts this chunk (CanimVertexStart, 0x8007759C): that file ends
 * inside chunk_51, and the display code after it is another file, whose data
 * follows. */
CanimTable *gCobjetAnims = 0;
Cobjet *gCobjetAnimated = 0;
VtEntry gCanimBaseVtable_def[7] __asm__("gCanimBaseVtable") = {
    VT_NONE,
    VT_FUNC(CanimBaseDelete),
    VT_FUNC(CanimBaseNewKey),
    VT_FUNC(CanimBaseUpdate),
    VT_FUNC(CanimBaseApplyKey),
    VT_FUNC(CanimBaseKeepState),
    VT_FUNC(CanimBaseStart),
};
VtEntry gCanimMoveCameraVtable_def[7] __asm__("_vt.15CanimMoveCamera") = {
    VT_NONE,
    VT_FUNC(CanimMoveCameraDelete),
    VT_FUNC(CanimMoveNewKey),
    VT_FUNC(CanimMoveCameraUpdate),
    VT_FUNC(CanimMoveApplyKey),
    VT_FUNC(CanimMoveKeepState),
    VT_FUNC(CanimMoveStart),
};
VtEntry gCanimMoveVtable_def[7] __asm__("_vt.9CanimMove") = {
    VT_NONE,
    VT_FUNC(CanimMoveDelete),
    VT_FUNC(CanimMoveNewKey),
    VT_FUNC(CanimMoveUpdate),
    VT_FUNC(CanimMoveApplyKey),
    VT_FUNC(CanimMoveKeepState),
    VT_FUNC(CanimMoveStart),
};
VtEntry gCanimSideVtable_def[7] __asm__("_vt.9CanimSide") = {
    VT_NONE,
    VT_FUNC(CanimSideDelete),
    VT_FUNC(CanimSideNewKey),
    VT_FUNC(CanimSideUpdate),
    VT_FUNC(CanimSideApplyKey),
    VT_FUNC(CanimSideKeepState),
    VT_FUNC(CanimSideStart),
};
VtEntry gCanimVertexVtable_def[7] __asm__("_vt.11CanimVertex") = {
    VT_NONE,
    VT_FUNC(CanimVertexDelete),
    VT_FUNC(CanimVertexNewKey),
    VT_FUNC(CanimVertexUpdate),
    VT_FUNC(CanimVertexApplyKey),
    VT_FUNC(CanimVertexKeepState),
    VT_FUNC(CanimVertexStart),
};

/* The text's mode, brightness and colour, the camera, view matrix and display in use,
 * this file's .data (0x800C885C); D_800C885E and D_800C885F aren't read. */
u8 D_800C885C = 0;
u8 D_800C885D = 0x80;
u8 D_800C885E = 0;
u8 D_800C885F = 0;
u8 D_800C8860 = 0;
u8 D_800C8861 = 0;
u8 D_800C8862 = 0;
Camera *gCamera = 0;
MATRIX *D_800C8868 = 0;
Display *gDisplay = 0;
int D_800C8870 = 0;

/* Two strings nothing reads, then the display base class's vtable, the end of
 * this file's .data (0x800C8874) */
char D_800C8874[] = "ERROR X%x";
char D_800C8880[] = "";
VtEntry gDisplayBaseVtable_def[15] __asm__("gDisplayBaseVtable") = {
    VT_NONE,
    VT_FUNC(DisplayBaseDelete),
    VT_FUNC(DisplayBaseSetup),
    VT_FUNC(DisplayBaseClose),
    VT_FUNC(DisplayBaseClear),
    VT_FUNC(DisplayBaseBeginFrame),
    VT_FUNC(DisplayBaseEndFrame),
    VT_FUNC(func_80078B78),
    VT_FUNC(DisplayBaseFlip),
    VT_FUNC(func_80078B90),
    VT_FUNC(func_80078B98),
    VT_FUNC(func_80078C6C),
    VT_FUNC(DisplayBaseAllocPackets),
    VT_FUNC(DisplayBaseFreePackets),
    VT_FUNC(DisplayBaseSelectScreen),
};

/* The end of the display table's file (DisplayTableStaticInit, its static
 * initializer, ends it): its uninitialized globals, in this order, this file's
 * .sbss (0x800CBC90; docs/data_map.md, ".bss"). */
extern "C" {
int gDisplayTableRefs_def asm("gDisplayTableRefs");
DisplayTable gDisplayTable_def asm("gDisplayTable");
}
