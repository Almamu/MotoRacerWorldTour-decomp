#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/strutil.h"
#include "stdarg.h"
#include "gte.h"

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
        gCobjetAngleObjects[i] = 0;
    }
    gCobjetAngleLast = -1;
}
