#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/strutil.h"
#include "stdarg.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "langimg/font.h"
#include "langimg/vrm.h"
#include "match.h"
#include "langimg/ui.h"
#include "langimg/seq.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "langimg/envmap.h"
#include "langimg/mesh.h"

/* The Cobjet file (docs/source_files.md): CName, Cobjet, the angle cache and the matrix stack,
 * to CobjetStaticInit (its static initializer) and MatRotationSV, its deferred inline. Once three
 * objects for their flags (the old chunk_02a and 02b, chunk_02c's CobjetAnglesCache, chunk_02d
 * and chunk_03's head); one with the game's flags, the angle cache's and matrix stack's tables
 * reached through their small declarations (cobjet.h) where the original builds an entry's
 * address with one la (docs/matching/issue-3-langimg-chunk02.md). */

CName::CName() {
    m_str = 0;
}

CName::~CName() {
    if (m_str) {
        delete m_str;
        m_str = 0;
    }
}

void CName::Set(const char *str) {
    if (str) {
        if (m_str) {
            delete m_str;
            m_str = 0;
        }
        int len = strlen(str) + 1;
        m_str = new char[len];
        strncpy(m_str, str, len);
        m_str[len - 1] = 0;
    }
}

char *CName::Get() {
    return m_str;
}

int CName::Equals(const char *str, int n, int x) {
    return strnicmp(str, m_str, n) == 0;
}

CNamed::CNamed() {
    m_flags = 0;
}

Cobjet::Cobjet() {
    Init();
}

Cobjet::~Cobjet() {
    if (m_lods) {
        delete[] m_lods;
        m_lods = 0;
    }
    if (m_links) {
        delete m_links;
        m_links = 0;
    }
}

static inline void ClearVector(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void Identity(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][1] = m->m[0][2] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][0] = m->m[1][2] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][0] = m->m[2][1] = 0;
}

static inline void ClearParts(Cobjet *o) {
    o->m_lods = 0;
    o->m_lodCount = 0;
}

/* The object reset: position, its own identity matrix (row by row: the
 * diagonal, the translation, then the other two, the later first), its
 * parts and links cleared, colour 0x808080. */
void Cobjet::Init() {
    ClearVector(&m_pos);
    m_matp = 0;
    Identity(&m_mat);
    // the original stores m_38 and m_3C twice; as plain stores flow's dead
    // store elimination drops this first pair (nothing reads them between)
    *(short *volatile *)&m_lods = 0;
    *(volatile s8 *)&m_lodCount = 0;
    m_lod = -1;
    m_sound = -1;
    m_startSound = -1;
    m_links = 0;
    m_45 = 0;
    m_drawn = 0;
    m_top = 0;
    ClearParts(this);
    m_palette = 0;
    m_color = 0x808080;
    m_tree = 0;
}

/* Functions on Cobjet with C linkage, built with GCC 2.91.66 like the
 * game's other plain functions (docs/matching/issue-3-langimg-chunk02.md). */

/* Sets up the object's parts (CobjetAllocLods) and the n part numbers that
 * follow; m_3D is the first that isn't -1. */
int CobjetSetLods(Cobjet *o, int a, int b, int n, ...) {
    int r = 0;
    int i;
    int j;
    int k;

    o->m_matp = 0;
    if (CobjetAllocLods(o, n)) {
        if (o->m_lods) {
            va_list ap;

            va_start(ap, n);
            for (i = 0; i < n; i++) {
                o->m_lods[i] = va_arg(ap, int);
            }
            va_end(ap);
        }
        j = 0;
        k = n;
        o->m_lod = -1;
    /* the test of j at the top, of m_3D at the bottom: a goto */
    top:
        if (j < k) {
            if (o->m_lods[j] != -1) {
                o->m_lod = j;
            }
            j++;
            if (o->m_lod == -1) {
                goto top;
            }
        }
        r = 1;
    }
    return r;
}

/* Points the object at a matrix; flag 0x40000 when it isn't its own. */
void CobjetSetMatrix(Cobjet *o, MATRIX *m, int own) {
    if (own) {
        o->m_flags &= ~0x40000;
    } else {
        o->m_flags |= 0x40000;
    }
    o->m_matp = m;
}

// A matrix's translation
static inline long *MatTrans02b(MATRIX *m) {
    return m->t;
}

// A matrix's translation set, all three loads first
static inline void SetTrans02b(MATRIX *m, Vector3 *v) {
    long x = v->vx;
    long y = v->vy;
    long z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void RotX02b(MATRIX *m, SVECTOR *a, int ang) {
    a->vx = ang;
    a->vy = 0;
    a->vz = 0;
    MatRotationSV(m, a);
    m->t[0] = m->t[1] = m->t[2] = 0;
}

static inline void RotY02b(MATRIX *m, SVECTOR *a, int ang) {
    a->vy = ang;
    a->vx = 0;
    a->vz = 0;
    MatRotationSV(m, a);
    m->t[0] = m->t[1] = m->t[2] = 0;
}

static inline void RotZ02b(MATRIX *m, SVECTOR *a, int ang) {
    a->vz = ang;
    a->vx = 0;
    a->vy = 0;
    MatRotationSV(m, a);
    m->t[0] = m->t[1] = m->t[2] = 0;
}

// The rotation, x, then y, then z: its matrices are the inline's locals, so their
// addresses are computed anew for each call, as the original's
static inline void RotXYZ02b(Cobjet *o, SVECTOR *rot) {
    MATRIX mx;
    SVECTOR a;
    MATRIX my;
    MATRIX mz;
    MATRIX res;
    MATRIX tmp;
    MATRIX *m;

    RotX02b(&mx, &a, rot->vx);
    RotY02b(&my, &a, rot->vy);
    RotZ02b(&mz, &a, rot->vz);
    m = o->m_matp;
    MatMul(&my, &mx, &tmp);
    VecRotateGte((Vector3 *)mx.t, (Vector3 *)tmp.t);
    VecAdd((Vector3 *)(MatTrans02b(&tmp)), (Vector3 *)my.t);
    MatMul(&tmp, &mz, &res);
    VecRotateGte((Vector3 *)mz.t, (Vector3 *)res.t);
    VecAdd((Vector3 *)res.t, (Vector3 *)(MatTrans02b(&tmp)));
    *m = res;
}

/* Sets the object's rotation (x, then y, then z) and position; with no
 * position it keeps its own. */
void CobjetSetRotationXYZ(Cobjet *o, SVECTOR *rot, Vector3 *pos) {
    Vector3 cur;

    if (!o->m_matp) {
        CobjetUseOwnMatrix(o);
    }
    if (!pos) {
        CobjetGetPosition(o, &cur);
    }
    if (rot) {
        RotXYZ02b(o, rot);
    }
    if (pos) {
        SetTrans02b(o->m_matp, pos);
    } else if (rot) {
        SetTrans02b(o->m_matp, &cur);
    }
}

// The rotation, x, then z, then y
static inline void RotXZY02b(Cobjet *o, SVECTOR *rot) {
    MATRIX mx;
    SVECTOR a;
    MATRIX my;
    MATRIX mz;
    MATRIX res;
    MATRIX tmp;
    MATRIX *m;

    RotX02b(&mx, &a, rot->vx);
    RotY02b(&my, &a, rot->vy);
    RotZ02b(&mz, &a, rot->vz);
    m = o->m_matp;
    MatMul(&mz, &mx, &tmp);
    VecRotateGte((Vector3 *)mx.t, (Vector3 *)tmp.t);
    VecAdd((Vector3 *)(MatTrans02b(&tmp)), (Vector3 *)mz.t);
    MatMul(&tmp, &my, &res);
    VecRotateGte((Vector3 *)my.t, (Vector3 *)res.t);
    VecAdd((Vector3 *)res.t, (Vector3 *)(MatTrans02b(&tmp)));
    *m = res;
}

/* As CobjetSetRotationXYZ, the rotation in the order x, z, y. */
void CobjetSetRotationXZY(Cobjet *o, SVECTOR *rot, Vector3 *pos) {
    Vector3 cur;

    if (!o->m_matp) {
        CobjetUseOwnMatrix(o);
    }
    if (!pos) {
        CobjetGetPosition(o, &cur);
    }
    if (rot) {
        RotXZY02b(o, rot);
    }
    if (pos) {
        SetTrans02b(o->m_matp, pos);
    } else if (rot) {
        SetTrans02b(o->m_matp, &cur);
    }
}

// The rotation, z then y then x, into the caller's mx: a parameter, so its
// address stays in a saved register as the original's
static inline void RotZYX02b(Cobjet *o, SVECTOR *rot, MATRIX *mx) {
    SVECTOR a;
    MATRIX my;
    MATRIX mz;
    MATRIX res;
    MATRIX tmp;
    MATRIX *m;

    RotX02b(mx, &a, rot->vx);
    RotY02b(&my, &a, rot->vy);
    RotZ02b(&mz, &a, rot->vz);
    m = o->m_matp;
    MatMul(&my, &mz, &tmp);
    VecRotateGte((Vector3 *)mz.t, (Vector3 *)tmp.t);
    VecAdd((Vector3 *)(MatTrans02b(&tmp)), (Vector3 *)my.t);
    MatMul(&tmp, mx, &res);
    VecRotateGte((Vector3 *)mx->t, (Vector3 *)res.t);
    VecAdd((Vector3 *)res.t, (Vector3 *)(MatTrans02b(&tmp)));
    *m = res;
}

/* Sets the object's rotation (in the order z, y, x) and, if given, its
 * position. */
void CobjetSetRotationZYX(Cobjet *o, SVECTOR *rot, Vector3 *pos) {
    MATRIX mx;

    if (!o->m_matp) {
        CobjetUseOwnMatrix(o);
    }
    if (rot) {
        RotZYX02b(o, rot, &mx);
    }
    if (pos) {
        SetTrans02b(o->m_matp, pos);
    }
}

/* Points the object at its own matrix. */
void CobjetUseOwnMatrix(Cobjet *o) {
    o->m_matp = &o->m_mat;
    o->m_flags &= ~0x40000;
}

/* The object's position (its matrix's translation). The two identical
 * arms (merged again by the jump pass) put `o` in a register of its own,
 * as the original's copy to $a2 shows; written once, `o` stays in $a0. */
void CobjetGetPosition(Cobjet *o, Vector3 *out) {
    if (o->m_matp) {
        out->vx = o->m_matp->t[0];
        out->vy = o->m_matp->t[1];
        out->vz = o->m_matp->t[2];
    } else {
        out->vx = o->m_matp->t[0];
        out->vy = o->m_matp->t[1];
        out->vz = o->m_matp->t[2];
    }
}

/* The object's angles, from the cache or its matrix. */
void CobjetGetAngles(Cobjet *o, SVECTOR *out) {
    if (!CobjetAnglesCached(o, out)) {
        SVECTOR b;
        SVECTOR a;

        MatAngles(o->m_matp, &a);
        b = a;
        *out = b;
    }
}

/* Empties the angle cache. */
void CobjetAnglesClear(void) {
    int i;

    for (i = 9; i >= 0; i--) {
        (&gCobjetAngleObjectsSmall)[i] = 0;
    }
    gCobjetAngleLast = -1;
}

/* Caches an object's angles, over the oldest entry. */
void CobjetAnglesCache(Cobjet *o, SVECTOR *v) {
    Cobjet **p;

    if (++gCobjetAngleLast >= 10) {
        gCobjetAngleLast = 0;
    }
    p = &gCobjetAngleObjects[gCobjetAngleLast];
    (&gCobjetAnglesSmall)[gCobjetAngleLast] = *v;
    *p = o;
}

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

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
            if ((&gCobjetAngleObjectsSmall)[i] == o) {
                *out = (&gCobjetAnglesSmall)[i];
                return 1;
            }
            if (--i < 0) {
                i = 9;
            }
        } while (i != start);
    }
    return 0;
}

void CobjetSetAngles(Cobjet *o, SVECTOR *v) {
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
    lod = (((m * 2 + x + y + z) * l->m_lodScale) >> 8) * 4 / ((l->m_14 << 12) * 3);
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
    gModelColour = o->m_color;
    {
        int *model = gModels->m_items[o->m_lods[lod]];

        if (o->m_flags & 0x2000) {
            gEnvMapTexture = (VrmTexture *)o->m_texture;
            gEnvMapIndex = -1;
        }
        ModelDraw(model, m);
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
    if (o->m_texture) {
        page = o->m_texture ? o->m_texture : prim[1];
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

    VecRotate(&c->m_inverse, (Vector3 *)o->m_matp->t, &v);
    VecAdd(&v, (Vector3 *)c->m_inverse.t);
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

            mat = &((MATRIX *)&gCobjetMatrixStackSmall)[gCobjetMatrixDepth];
            CompMatrixTo02b(&c->m_inverse, m, mat);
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
                mat = &((MATRIX *)&gCobjetMatrixStackSmall)[gCobjetMatrixDepth];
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
                        ModelDrawSprite(gModels->m_items[o->m_lods[lod]], mat);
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
                        ModelDrawCopies(gModels->m_items[o->m_lods[lod]], &gCamera->m_C0);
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
                    gModelPalette = o->m_palette << 24;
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

        if (o && !(o->m_flags & 0x2800D841) && (o->m_flags & 0xC0000000) == (u32)(kind << 30) &&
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

/* chunk_03's head (docs/matching/issue-4-langimg-chunk03.md) */

/* The subclasses' constructors set the vtable pointer (Cobjet + 0x50)
 * themselves (cobjet.h). */
#define SET_VTABLE(o, vt) (*(void **)((char *)(o) + 0x50) = (vt))

extern "C" {
extern int gCobjetRefs;
void CobjetStaticInit(void);
}

static inline Cobjet *Next(Cobjet *o) {
    return o->m_tree ? o->m_tree->m_next : 0;
}

static inline Cobjet *First(Cobjet *o) {
    return o->m_tree ? o->m_tree->m_first : 0;
}

/* Draws the list's objects from start on, n of them: their drawn flags
 * cleared first, then each top object's tree. */
void CobjetListDraw(CobjetList *l, int start, int n) {
    Cobjet **p;
    Cobjet *o;
    int i;

    gModelInScratch = 0;
    if (n > 0) {
        i = n;
        p = l->m_items + start;
        do {
            o = *p;
            if (o && !(o->m_flags & 1)) {
                o->m_drawn = 0;
            }
            p++;
        } while (--i);
        i = n;
        p = l->m_items + start;
        do {
            o = *p;
            if (o && o->m_top && !(o->m_flags & 1)) {
                if (CobjetDrawTree((CobjetModel *)o, 0, 0)) {
                    l->m_drawn++;
                }
            }
            p++;
        } while (--i);
    }
}

/* Makes room for n part numbers. */
int CobjetAllocLods(Cobjet *o, int n) {
    int r = 0;

    if (n > 0) {
        if (o->m_lods) {
            delete[] o->m_lods;
            o->m_lods = 0;
        }
        r = (o->m_lods = new short[n]) != 0;
        o->m_lodCount = n;
        o->m_lod = 0;
    }
    return r;
}

/* The model of the object's current part, or 0. */
int *CobjetGetModel(Cobjet *o) {
    int *r = 0;

    if (o->m_lodCount > 0) {
        r = gModels->m_items[o->m_lods[o->m_lod]];
    }
    return r;
}

/* Sets m_3F, through SceneSoundStop and SceneSoundStart; -1 clears it. */
void CobjetSetSound(Cobjet *o, int v) {
    if (v == -1) {
        if (o->m_sound != v) {
            SceneSoundStop(o);
        }
    } else if (o->m_sound != v) {
        if (o->m_sound != -1) {
            SceneSoundStop(o);
        }
        o->m_sound = v;
        SceneSoundStart(o);
    }
}

void CobjetStartSound(Cobjet *o) {
    CobjetSetSound(o, o->m_startSound);
}

/* Clears m_2C on the object's linked entries with that id (-1: all). */
void CobjetStopAnims(Cobjet *o, int id) {
    CobjetLink *l;

    for (l = o->m_links; l; l = l->m_next) {
        CanimBase *e = gCobjetAnims->m_items[l->m_index];

        if (e && (id == -1 || e->m_id == id)) {
            e->m_nextKey = 0;
        }
    }
}

/* Restarts the object's linked entries with that id (-1: all). */
void CobjetRestartAnims(Cobjet *o, int id) {
    CobjetLink *l;

    for (l = o->m_links; l; l = l->m_next) {
        CanimBase *e = gCobjetAnims->m_items[l->m_index];

        if (e && (id == -1 || e->m_id == id)) {
            CanimSeek(e, 0, 0, 0);
            e->ApplyKey();
            e->Start(0, 0, 1, -1);
        }
    }
}

/* Applies a linked entry to the object once (flags 0xF000 force it, 0xF00
 * holds it back): for types 3 to 5, on an object without a matrix, its
 * position and CobjetSetAngles. */
int CobjetApplyAnim(Cobjet *o, CanimMove *e) {
    int r = 0;
    int ok;
    int unused[8] UNUSED; /* the frame's 0x20 bytes of locals */

    if (!(e->m_flags & 0xF00)) {
        gCobjetAnimated = o;
        if (e->m_flags & 0xF000) {
            o->m_flags |= 0x200;
            ok = 1;
        } else {
            ok = e->Update();
        }
        if (ok) {
            switch (e->m_id) {
            case 3:
            case 4:
            case 5:
                if (!o->m_matp) {
                    Vector3 *p = &e->m_pos;

                    if ((e->m_moveFlags << 16) >> 28) { /* bits 12-15, signed */
                        o->m_flags |= 0x200;
                        o->m_matp->t[0] = p->vx;
                        o->m_matp->t[1] = p->vy;
                        o->m_matp->t[2] = p->vz;
                    }
                    if (e->m_turnFlags << 8) { /* bits 0-23 */
                        CobjetSetAngles(o, &e->m_ang);
                        o->m_flags |= 0x200;
                    }
                }
                break;
            default:
                o->m_flags |= 0x200;
                break;
            }
            e->m_flags &= ~0xF000;
            r = 1;
        }
    }
    return r;
}

/* Puts an object in the list's slot i, the one there removed first. */
int CobjetListSet(CobjetList *l, int i, Cobjet *o) {
    int r = 0;

    if (l->m_items && i >= 0 && i < l->m_count) {
        CobjetListDelete(l, i);
        r = 1;
        l->m_items[i] = o;
    }
    return r;
}

/* Deletes the object in the list's slot i. */
void CobjetListDelete(CobjetList *l, int i) {
    if (l->m_items && i >= 0 && i < l->m_count && l->m_items[i]) {
        delete l->m_items[i];
        l->m_items[i] = 0;
    }
}

/* The list's object of that name, or 0. */
Cobjet *CobjetListFind(CobjetList *l, const char *name, int len) {
    Cobjet *r = 0;
    int i = CobjetListFindIndex(l, name, len);

    if (i != -1) {
        r = l->m_items[i];
    }
    return r;
}

/* The slot of the list's last object of that name (lower-cased, at most
 * len characters; -1: whole), or -1. */
int CobjetListFindIndex(CobjetList *l, const char *name, int len) {
    char buf[32];
    int r = -1;
    int count = l->m_count;
    int n;
    int i;
    char *p;
    u8 c;
    Cobjet **o;
    const char *q;

    if (name && count > 0) {
        p = buf;
        q = name;
        n = 31;
        if (len > 0 && n < len) {
            n = len;
        }
        c = *name;
        *p = c;
        goto lower;
    next:
        q++;
        c = *q;
        if (!*(s8 *)q) {
            goto end;
        }
        *p = c;
    lower:
        if (c >= 'A' && c <= 'Z') {
            *p = c + 0x20;
        }
        p++;
        if (--n > 0) {
            goto next;
        }
    end:
        i = count - 1;
        *p = 0;
        o = &l->m_items[i];
        if (o) {
            if (len != -1) {
                do {
                    if (*o && (*o)->Equals(buf, len, 1)) {
                        r = i;
                        break;
                    }
                    i--;
                    o--;
                } while (i >= 0);
            } else {
                do {
                    if (*o && (*o)->Equals(buf, 0x20, 1)) {
                        r = i;
                        break;
                    }
                    i--;
                    o--;
                } while (i >= 0);
            }
        }
    }
    return r;
}

/* The list's first free slot, or -1. */
int CobjetListFreeSlot(CobjetList *l) {
    int r = -1;
    int i;
    Cobjet **p;

    if (l->m_items) {
        int n;
        int none;

        /* an empty loop keeps i = 0 before the loads (found by the permuter) */
        do {
            i = 0;
        } while (0);
        n = l->m_count;
        p = l->m_items;
        none = -1;
    top:
        if (i < n) {
            if (!*p) {
                r = i;
            }
            p++;
            i++;
            if (r == none) {
                goto top;
            }
        }
    }
    return r;
}

/* The list's object whose tree has child first or next (CobjetListFindParentIndex). */
Cobjet *CobjetListFindParent(CobjetList *l, Cobjet *child, int *first) {
    int i = CobjetListFindParentIndex(l, child, first);
    Cobjet *r = 0;

    if (i >= 0) {
        r = l->m_items[i];
    }
    return r;
}

/* The slot of the list's object whose tree has child as its first child
 * (*first = 1) or next sibling (*first = 0), or -1. */
int CobjetListFindParentIndex(CobjetList *l, Cobjet *child, int *first) {
    int r = -1;
    int i;

    *first = 1;
    if (child && l->m_items) {
        int one;
        int none;

        i = 0;
        one = 1;
        none = -1;
    top:
        if (i < l->m_count) {
            Cobjet *o = l->m_items[i];

            if (o && o->m_tree) {
                if (o->m_tree->m_first == child) {
                    r = i;
                    *first = one;
                } else if (o->m_tree->m_next == child) {
                    r = i;
                    *first = 0;
                }
            }
            i++;
            if (r == none) {
                goto top;
            }
        }
    }
    return r;
}

/* CobjetCameraMotion's constructor: no target. */
CobjetCameraMotion *CobjetCameraMotionInit(CobjetCameraMotion *o) {
    CobjetInit(o);
    SET_VTABLE(o, gCobjetCameraMotionVtable);
    o->m_target = -1;
    return o;
}

/* CobjetLightMotion's constructor. */
CobjetLightMotion *CobjetLightMotionInit(CobjetLightMotion *o) {
    CobjetInit(o);
    SET_VTABLE(o, gCobjetLightMotionVtable);
    o->m_54 = -1;
    return o;
}

/* CobjetInterface's constructor: a tree of its own. */
CobjetInterface *CobjetInterfaceInit(CobjetInterface *o) {
    CobjetTree *t;

    CobjetInit(o);
    SET_VTABLE(o, gCobjetInterfaceVtable);
    o->m_ownTree.m_first = 0;
    o->m_ownTree.m_next = 0;
    t = (CobjetTree *)__builtin_new(sizeof(CobjetTree));
    t->m_first = 0;
    t->m_next = 0;
    o->m_tree = t;
    o->m_following = 0;
    o->m_after = 0;
    o->m_isFirst = 0;
    return o;
}

/* CobjetInterface's destructor. */
void CobjetInterfaceDelete(CobjetInterface *o, int flags) {
    SET_VTABLE(o, gCobjetInterfaceVtable);
    if (o->m_tree) {
        __builtin_delete(o->m_tree);
        o->m_tree = 0;
    }
    CobjetDelete(o, flags);
}

/* Puts g in the list's tree in front of c: g takes c's place and c
 * becomes g's first child. */
void CobjetInterfaceInsert(CobjetList *l, CobjetInterface *g, Cobjet *c) {
    int first;
    Cobjet *parent;
    Cobjet *last;
    Cobjet *prev;
    int n;

    if (g && c) {
        parent = CobjetListFindParent(l, c, &first);
        last = c;
        prev = parent;
        if (first) {
            prev = 0;
        }
        while (Next(last)) {
            prev = last;
            last = Next(last);
        }
        if (!last->m_tree) {
            last->m_tree = &g->m_ownTree;
        }
        if (first) {
            n = CobjetCountNext(c);
            if (n >= 2) {
                if (parent) {
                    parent->m_tree->m_first = last;
                }
                last->m_tree->m_next = Next(c);
                prev->m_tree->m_next = g;
                c->m_tree->m_next = First(g);
                g->m_tree->m_first = c;
                g->m_after = prev;
                g->m_isFirst = 0;
            } else if (n == 1) {
                if (parent) {
                    parent->m_tree->m_first = last;
                }
                last->m_tree->m_next = g;
                c->m_tree->m_next = First(g);
                g->m_tree->m_first = c;
                g->m_after = last;
                g->m_isFirst = 0;
            } else {
                if (parent) {
                    parent->m_tree->m_first = g;
                }
                c->m_tree->m_next = g->m_following;
                g->m_tree->m_first = c;
                g->m_after = parent;
                g->m_isFirst = 1;
            }
        } else {
            g->m_isFirst = 0;
            if (parent) {
                parent->m_tree->m_next = last;
            }
            if (c == prev) {
                last->m_tree->m_next = g;
                g->m_after = last;
            } else {
                last->m_tree->m_next = Next(c);
                prev->m_tree->m_next = g;
                g->m_after = prev;
            }
            g->m_tree->m_first = c;
            c->m_tree->m_next = g->m_following;
        }
    }
    CobjetListFindTops(l);
}

/* Next, computed into a local first */
static inline Cobjet *NextOf(Cobjet *o) {
    Cobjet *n = 0;

    if (o->m_tree) {
        n = o->m_tree->m_next;
    }
    return n;
}

/* Takes g out of the list's tree again (CobjetInterfaceInsert's undo). */
void CobjetInterfaceRemove(CobjetList *l, CobjetInterface *g) {
    Cobjet *o;
    Cobjet *next;
    int found;

    if (g) {
        if (g->m_after) {
            if (g->m_isFirst) {
                Cobjet *c = g->m_tree->m_first;

                c->m_tree->m_next = 0;
                g->m_after->m_tree->m_first = c;
            } else {
                g->m_after->m_tree->m_next = g->m_tree->m_first;
            }
        }
        o = g->m_tree->m_first;
        if (o) {
            next = NextOf(o);
            found = 0;
            if (g->m_following && next) {
            loop:
                if (!o) {
                    goto out;
                }
                if (next == g->m_following) {
                    found = 1;
                    o->m_tree->m_next = 0;
                } else {
                    o = next;
                    if (next) {
                        next = NextOf(next);
                    }
                }
                if (found) {
                    goto out;
                }
                if (next) {
                    goto loop;
                }
            }
        }
    out:
        g->m_tree->m_first = g->m_following;
        g->m_after = 0;
    }
    CobjetListFindTops(l);
}

/* Sets and clears flags on the list's objects from..to. */
void CobjetListSetFlags(CobjetList *l, int set, int clear, int from, int to) {
    Cobjet **p = l->m_items + from;
    int n;

    if (to >= l->m_count) {
        to = l->m_count - 1;
    }
    n = to - from + 1;
    if (n > 0) {
        do {
            if (*p) {
                (*p)->m_flags = ((*p)->m_flags | set) & ~clear;
            }
            p++;
        } while (--n);
    }
}

/* Resolves the texture blocks of the list's models and prims once ("BLKS"
 * blocks become addresses), and the 2D item lists' (UiListResolve). */
void CobjetListResolveTextures(CobjetList *l) {
    int i;

    for (i = 0; i < l->m_count; i++) {
        int done = 0x20000000;
        int magic = 0x534B4C42;
        int two = 2;
        Cobjet *o = l->m_items[i];
        int *prim;

        if (!o) {
            continue;
        }
        /* an empty loop around the rest: its registers' weights (found by the
         * permuter) */
        do {
            if (o->m_flags & 1) {
                if (!(o->m_flags & 0x40)) {
                    continue;
                }
                prim = *(int **)&o->m_pos.vz;
            } else if (o->m_flags & 0x2000) {
                VrmChunk *b = VrmFindChunk(((CobjetModel *)o)->m_texture);

                if (b && b->m_tag == magic) {
                    ((CobjetModel *)o)->m_texture = (int)(gVrmData + b->m_offset);
                }
                continue;
            } else if (o->m_flags & 0x40) {
                prim = ((CobjetModel *)o)->m_prim;
            } else {
                continue;
            }
            if (!(prim[0] & 7)) {
                if (gVrmChunks && !(prim[0] & done)) {
                    VrmChunk *b = VrmFindChunk(prim[2]);

                    if (b && b->m_tag == magic) {
                        prim[2] = (int)(gVrmData + b->m_offset);
                    }
                    prim[0] |= done;
                }
            } else if ((prim[0] & 7) == two) {
                UiListResolve((UiList *)prim[2]);
            }
        } while (0);
    }
}

/* The file's static initializer (docs/source_files.md): two empty loops, of 10 and 32,
 * the first under its users count; probably its tables' trivial constructors (the angle
 * cache's 10 entries, the matrix stack's 32). */
void CobjetStaticInit(void) {
    int i;

    if (++gCobjetRefs == 1) {
        i = 10;
        while (i--) {
        }
    }
    i = 32;
    while (i--) {
    }
}

/* CobjetCameraMotion's destructor. */
void CobjetCameraMotionDelete(CobjetCameraMotion *o, int flags) {
    CobjetDelete(o, flags);
}

/* CobjetLightMotion's destructor. */
void CobjetLightMotionDelete(CobjetLightMotion *o, int flags) {
    CobjetDelete(o, flags);
}

/* A rotation matrix from three angles (MatRotation). */
void MatRotationSV(MATRIX *m, SVECTOR *r) {
    MatRotation(m, r->vx, r->vy, r->vz);
}

/* The file's vtables, its last data (0x800C4948): chunk_03's three classes
 * (their destructors end the file, at CobjetStaticInit) and chunk_02a's Cobjet. */
extern "C" {
// clang-format off
VtEntry gCobjetInterfaceVtable_def[2] __asm__("_vt.15CobjetInterface") = {VT_NONE, VT_FUNC(CobjetInterfaceDelete)};
VtEntry gCobjetCameraMotionVtable_def[2] __asm__("_vt.18CobjetCameraMotion") = {VT_NONE, VT_FUNC(CobjetCameraMotionDelete)};
VtEntry gCobjetLightMotionVtable_def[2] __asm__("_vt.17CobjetLightMotion") = {VT_NONE, VT_FUNC(CobjetLightMotionDelete)};
VtEntry gCobjetVtable[2] __asm__("_vt.6Cobjet") = {VT_NONE, VT_FUNC(CobjetDelete)};
// clang-format on
}

/* The .sbss of the matrix stack's file (chunk_02a, 02c and this one, to
 * MatRotationSV, after CobjetStaticInit, its static initializer,
 * whose users count is gCobjetRefs): 0x800CA350, in this order, under names of
 * their own so the order is theirs (docs/data_map.md, ".bss"). */
extern "C" {
MATRIX gCobjetMatrixStack_def[32] asm("gCobjetMatrixStack");
Cobjet *gCobjetAngleObjects_def[10] asm("gCobjetAngleObjects");
int D_800CA778_def asm("gCobjetRefs");
SVECTOR gCobjetAngles_def[10] asm("gCobjetAngles");
}
