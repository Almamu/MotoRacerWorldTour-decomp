#include "common.h"
#include "langimg/cobjet.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* chunk_02b from CobjetAnglesCached on, built like it without chunk_02c's split
 * addresses (docs/matching/issue-3-langimg-chunk02.md). */

/* The angle cache's last entry and the matrix stack's depth, the file's .data
 * (0x800C493C; D_800C4940 isn't read) */
int gCobjetAngleLast = 0;
int D_800C4940 = 0x5F6D;
int gCobjetMatrixDepth = -1;

/* An object's angles from the cache, newest first; 0 if not there. */
int CobjetAnglesCached(Cobjet *o, SVECTOR *out) {
    int i = gCobjetAngleLast;
    int start = i;

    if (i >= 0) {
        do {
            if (gCobjetAngleObjects[i] == o) {
                *out = gCobjetAngles[i];
                return 1;
            }
            if (--i < 0) {
                i = 9;
            }
        } while (i != start);
    }
    return 0;
}

void func_80016998(Cobjet *o, SVECTOR *v) {
}

void CobjetRotateX(Cobjet *o, int angle) {
}

void CobjetRotateY(Cobjet *o, int angle) {
}

void CobjetRotateZ(Cobjet *o, int angle) {
}

/* Sets m_44 on the object and, unless already set, its subtree. */
void CobjetSetTop(Cobjet *o, int v, int force) {
    if (force || o->m_top == -1) {
        o->m_top = v;
        if (o->m_tree) {
            if (o->m_tree->m_first) {
                CobjetSetTop(o->m_tree->m_first, 0, 1);
            }
            if (o->m_tree->m_next) {
                CobjetSetTop(o->m_tree->m_next, 0, 1);
            }
        }
    }
}

/* How many objects follow this one along m_40->m_next. */
int CobjetCountNext(Cobjet *o) {
    int n = 0;
    Cobjet *p = o->m_tree ? o->m_tree->m_next : 0;

    while (p) {
        n++;
        p = p->m_tree ? p->m_tree->m_next : 0;
    }
    return n;
}

/* The level of detail for a point: its distance to the camera, scaled
 * (0 to 3). */
static inline int CameraLod(Vector3 *pos) {
    Camera *c = gCamera;
    Vector3 d;
    CameraLens *l;
    int x, y, z, m, lod;

    VecSubTo(&d, pos, &c->m_pos);
    l = c->m_lens;
    x = d.vx;
    y = d.vy;
    z = d.vz;
    if (x < 0) {
        x = -x;
    }
    if (y < 0) {
        y = -y;
    }
    if (z < 0) {
        z = -z;
    }
    m = x;
    if (m < y) {
        m = y;
    }
    if (m < z) {
        m = z;
    }
    lod = (((m * 2 + x + y + z) * l->m_48) >> 8) * 4 / ((l->m_14 << 12) * 3);
    if ((u32)lod > 3) {
        lod = 3;
    }
    return lod;
}

/* Draws the object's model, its level of detail chosen by its distance to
 * the camera. */
void CobjetDrawModel(CobjetModel *o, MATRIX *m) {
    Vector3 pos;
    int d;
    int lod;

    pos = *(Vector3 *)o->m_matp->t;
    d = o->m_lodCount >= 2 ? CameraLod(&pos) : 0;
    lod = d;
    if (lod >= o->m_lodCount) {
        lod = o->m_lodCount - 1;
    }
    o->m_lod = lod;
    D_800C8900 = o->m_color;
    {
        int *model = gModels->m_items[o->m_lods[lod]];

        if (o->m_flags & 0x2000) {
            D_800CBCA4 = o->m_54;
            D_800CBCA0 = -1;
        }
        func_8007C354(model, m);
    }
}

/* The ZSF and the translation written one ctc2 at a time (GTE_CTC2): an
 * insn between the Z scale's division and tx's load keeps local alloc's
 * widened lives off $a0, and ty dying before tz ranks it first (group
 * 1aa). The page tested twice and the prim read again give the original's
 * copy of the prim in $a2 (as Cobjet2dVFontsDraw); the Z scale's 1.5 half in a
 * variable of its own puts the lens in $v0. */
/* Projects the point at the matrix's position and, if the triangle
 * around it faces the camera, draws the object's prim there. */
void CobjetDrawPrim(CobjetModel *o, MATRIX *m) {
    Camera *c = gCamera;
    MATRIX rot;
    MATRIX *rp = &rot;
    long d[3];
    long *a;
    long *b;
    CameraLens *l;
    int *prim;
    int page;
    int zsf3, zsf4;
    int tx, ty, tz;
    int flag;
    int opz;
    int sxy;

    MatMul(&c->m_view, m, rp);
    {
        long x = m->t[0];

        a = m->t;
        x -= c->m_view.t[0];
        b = c->m_view.t;
        {
            long y = a[1];
            long z = a[2];

            y -= b[1];
            z -= b[2];
            d[0] = x;
            d[1] = y;
            d[2] = z;
        }
    }
    VecRotateGte((Vector3 *)d, (Vector3 *)rot.t);
    l = gCamera->m_lens;
    {
        int num = l->m_1C << 16;
        int h = l->m_14 << 14;

        zsf3 = num / ((l->m_14 << 15) + h);
        zsf4 = num / (l->m_14 << 16);
    }
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
    tx = rot.t[0] >> 2;
    ty = rot.t[1] >> 2;
    tz = rot.t[2] >> 2;
    GTE_SET_ROT(rp);
    GTE_CTC2(tx, 5);
    GTE_CTC2(ty, 6);
    GTE_CTC2(tz, 7);
    prim = o->m_prim;
    page = prim[1];
    if (o->m_54) {
        page = o->m_54 ? o->m_54 : prim[1];
    }
    GTE_MTC2(0xFF00FF00, 0);
    GTE_MTC2(0, 1);
    GTE_MTC2(0x1000000, 2);
    GTE_MTC2(0, 3);
    GTE_MTC2(0x100, 4);
    GTE_MTC2(0, 5);
    GTE_RTPT();
    GTE_CFC2(flag, 31);
    GTE_NCLIP();
    GTE_MFC2(opz, 24);
    if (opz > 0) {
        GTE_MTC2(0, 0);
        GTE_MTC2(0, 1);
        GTE_RTPS();
        GTE_MFC2(sxy, 14);
        if ((o->m_prim[0] & 7) == 1) {
            CobjetTextDrawLetters(o->m_prim, page, (short)sxy, sxy >> 16);
        } else {
            CobjetTextDrawItem(o->m_prim, page, (short)sxy, sxy >> 16);
        }
    }
}

// out = m0 * m1, translation included, through a local
static inline void CompMatrixTo02b(MATRIX *m0, MATRIX *m1, MATRIX *out) {
    MATRIX tmp;

    MatMul(m0, m1, &tmp);
    VecRotateGte((Vector3 *)m1->t, (Vector3 *)tmp.t);
    VecAdd((Vector3 *)tmp.t, (Vector3 *)m0->t);
    *out = tmp;
}

// A vector into a matrix's translation
static inline void TSet02d(MATRIX *m, Vector3 *s) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

// A vector copied through locals
static inline void VSet02d(Vector3 *d, Vector3 *s) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// The object's position seen from the camera, through a vector of its own
static inline void CamPos02b(Vector3 *pos, CobjetModel *o) {
    Camera *c = gCamera;
    Vector3 v;

    VecRotate(&c->m_20, (Vector3 *)o->m_matp->t, &v);
    VecAdd(&v, (Vector3 *)c->m_20.t);
    VecAddToV(pos, &gCamera->m_pos, &v);
}

/* The translation copies field by field through locals (TSet02d, VSet02d),
 * and the vectors of the draw (tpos at 0x10, v at 0x20) declared once
 * after the matrix, so that the child block's saved matrix and position go
 * above them at 0x30 and 0x50 (docs/matching/issue-3-langimg-chunk02.md) */
/* Draws an object and its tree: its matrix put on the matrix stack
 * (composed with its parent's, or the camera's for a camera-attached
 * one), the object drawn as its flags say, then its next sibling and its
 * first child. Returns whether it was drawn. */
int CobjetDrawTree(CobjetModel *o, MATRIX *parent, int hidden) {
    int r = 0;
    int flags;
    MATRIX *mat;
    int draw;
    int vis;

    gCobjetMatrixDepth++;
    flags = o->m_flags;
    if (!hidden) {
        if (!(flags & 2) && (!o->m_tree || (!o->m_tree->m_first && !o->m_tree->m_next))) {
            o->m_drawn = 1;
        } else if ((flags & 0x300) == 0x100 || (flags & 0x100000)) {
            o->m_drawn = 1;
        }
    }
    if (!o->m_drawn) {
        Camera *c;

        if ((flags & 0x20000) && (c = gCamera)) {
            MATRIX *m = o->m_matp;

            mat = &gCobjetMatrixStack[gCobjetMatrixDepth];
            CompMatrixTo02b(&c->m_20, m, mat);
            {
                Vector3 pos;
                Vector3 *pp = &pos;

                CamPos02b(pp, o);
                {
                    long x = pp->vx;
                    long y = pp->vy;
                    long z = pp->vz;

                    mat->t[0] = x;
                    mat->t[1] = y;
                    mat->t[2] = z;
                }
            }
            flags |= 0x12;
        } else {
            MATRIX *m = o->m_matp;

            if (parent) {
                mat = &gCobjetMatrixStack[gCobjetMatrixDepth];
                CompMatrixTo02b(parent, m, mat);
            } else {
                mat = m;
            }
        }
        Vector3 tpos;
        Vector3 v;

        draw = 0;
        if (((flags & 0x12) == 0x12 || (flags & 0x10000000)) && !hidden) {
            draw = 1;
        }
        vis = 0;
        if (o->m_lods && o->m_lod != -1 && o->m_lods[o->m_lod] != -1) {
            if (!(flags & 0x2000000)) {
                vis = 1;
            }
        }
        if (draw) {
            r = 1;
            if (flags & 0x40) {
                CobjetDrawPrim(o, mat);
            } else if (vis) {
                if (flags & 0x20) {
                    if (flags & 0x200000) {
                        int lod = o->m_lodCount > 0 ? 0 : o->m_lodCount - 1;

                        o->m_lod = lod;
                        func_80079DC0(gModels->m_items[o->m_lods[lod]], mat);
                    } else if (flags & 0x400) {
                        {
                            long x = mat->t[0];
                            long y = mat->t[1];
                            long z = mat->t[2];

                            tpos.vx = x;
                            tpos.vy = y;
                            tpos.vz = z;
                        }
                        TSet02d(&gCamera->m_C0, &tpos);
                        CobjetDrawModel(o, &gCamera->m_C0);
                    } else if (flags & 0x8000000) {
                        int lod = o->m_lodCount > 0 ? 0 : o->m_lodCount - 1;

                        o->m_lod = lod;
                        func_8007A198(gModels->m_items[o->m_lods[lod]], &gCamera->m_C0);
                    } else {
                        {
                            long x = mat->t[0];
                            long y = mat->t[1];
                            long z = mat->t[2];

                            tpos.vx = x;
                            tpos.vy = y;
                            tpos.vz = z;
                        }
                        TSet02d(&gCamera->m_A0, &tpos);
                        CobjetDrawModel(o, &gCamera->m_A0);
                    }
                } else {
                    D_800C88FC = o->m_palette << 24;
                    CobjetDrawModel(o, mat);
                }
            }
        }
        {
            long x = mat->t[0];
            long y = mat->t[1];
            long z = mat->t[2];

            tpos.vx = x;
            tpos.vy = y;
            tpos.vz = z;
        }
        VSet02d(&o->m_pos, &tpos);
        if (o->m_tree) {
            CobjetModel *child;

            if (o->m_tree->m_next) {
                CobjetDrawTree((CobjetModel *)o->m_tree->m_next, parent, hidden);
            }
            child = (CobjetModel *)o->m_tree->m_first;
            if (child) {
                if (flags & 0x1000) {
                    MATRIX save = *child->m_matp;
                    Vector3 pos;
                    Cobjet *g;

                    if (child->m_tree && (g = child->m_tree->m_next) && g->m_matp) {
                        pos = child->m_pos;
                        VecAddToV(&v, &((CobjetInterface *)o)->m_offset, &pos);
                        TSet02d(g->m_matp, &v);
                    }
                    pos = *(Vector3 *)child->m_matp->t;
                    *child->m_matp = *o->m_matp;
                    child->m_matp->t[0] = pos.vx;
                    child->m_matp->t[1] = pos.vy;
                    child->m_matp->t[2] = pos.vz;
                    CobjetDrawTree(child, mat, hidden);
                    VSet02d(&pos, (Vector3 *)child->m_matp->t);
                    *child->m_matp = save;
                    child->m_matp->t[0] = pos.vx;
                    child->m_matp->t[1] = pos.vy;
                    child->m_matp->t[2] = pos.vz;
                } else {
                    CobjetDrawTree(child, mat, hidden);
                }
            }
        }
        o->m_drawn = 1;
        o->m_flags &= ~0x10;
    }
    gCobjetMatrixDepth--;
    return r;
}

/* Scales the parts that the list's objects of a kind use. */
void CobjetListScaleModels(CobjetList *l, CobjetPartList *parts, int a, int b, int kind) {
    s8 used[256];
    int n;
    int i;

    if (!parts) {
        return;
    }
    n = parts->m_count;
    memset(used, 0, n);
    for (i = 0; i < l->m_count; i++) {
        Cobjet *o = l->m_items[i];

        if (o && !(o->m_flags & 0x2800D841) && (o->m_flags & 0xC0000000) == (kind << 30) &&
            o->m_lods) {
            int k;

            for (k = 0; k < o->m_lodCount; k++) {
                used[o->m_lods[k]] = 1;
            }
        }
    }
    for (i = 0; i < n; i++) {
        if (used[i]) {
            int v = (parts->m_items[i]->m_size >> 8) * a;

            parts->m_items[i]->m_0C = (b << 16) / (v * 3);
            parts->m_items[i]->m_0E = (b << 16) / (v * 4);
        }
    }
}

/* Resets m_44 on the list's objects, then sets it again down their trees
 * (objects with flag 1 left alone). */
void CobjetListFindTops(CobjetList *l) {
    int n;
    Cobjet **p;
    Cobjet *o;

    n = l->m_count;
    p = l->m_items;
    do {
        o = *p;
        if (o && !(o->m_flags & 1)) {
            o->m_top = -1;
        }
        p++;
    } while (--n);
    n = l->m_count;
    p = l->m_items;
    do {
        o = *p;
        if (o && !(o->m_flags & 1)) {
            CobjetSetTop(o, 1, 0);
        }
        p++;
    } while (--n);
}

/* The file's vtables, its last data (0x800C4948): chunk_03's three classes
 * (their destructors end the file, at func_80018814) and chunk_02a's Cobjet. */
extern "C" {
// clang-format off
VtEntry gCobjetInterfaceVtable_def[2] __asm__("_vt.15CobjetInterface") = {VT_NONE, VT_FUNC(CobjetInterfaceDelete)};
VtEntry gCobjetCameraMotionVtable_def[2] __asm__("_vt.18CobjetCameraMotion") = {VT_NONE, VT_FUNC(CobjetCameraMotionDelete)};
VtEntry gCobjetLightMotionVtable_def[2] __asm__("_vt.17CobjetLightMotion") = {VT_NONE, VT_FUNC(CobjetLightMotionDelete)};
VtEntry gCobjetVtable[2] __asm__("_vt.6Cobjet") = {VT_NONE, VT_FUNC(CobjetDelete)};
// clang-format on
}
