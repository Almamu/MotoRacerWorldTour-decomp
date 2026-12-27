#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/camera.h"
#include "langimg/race.h"
#include "langimg/trackcam.h"

// Vectors kept as three small words each (read through $gp one by one): the eye's easing in is
// the cubic Cubic t^3 + Quad t^2 + Linear t + Start, t the frames since it began
extern int gTrackCamLastX, gTrackCamLastY, gTrackCamLastZ; // last frame's
extern int gTrackCamMoveX, gTrackCamMoveY, gTrackCamMoveZ; // its move
extern int gTrackCamCubicX, gTrackCamCubicY, gTrackCamCubicZ;
extern int gTrackCamQuadX, gTrackCamQuadY, gTrackCamQuadZ;
extern int gTrackCamLinearX, gTrackCamLinearY, gTrackCamLinearZ;
extern int gTrackCamStartX, gTrackCamStartY, gTrackCamStartZ;
extern int gTrackCamEyeX, gTrackCamEyeY, gTrackCamEyeZ; // where the camera looks from
#define VEC61(a) ((Vector3 *)&a)
extern short gSinCosTable[][2];
extern int D_800CA940;

extern "C" {
int ratan2(long y, long x);
}

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_61", WorldViewDrawGT3);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_61", WorldViewDrawGT4);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_61", WorldViewDrawFT3);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_61", WorldViewDrawFT4);

// What WorldViewDrawSectors draws a strip's parts with
struct Strip61 {
    u8 m_00[8];
    void *m_08;
    u8 m_0C[0xC];
    int m_18; // the translation
    int m_1C;
    int m_20;
};
// A strip: its four lists of parts, two of each (by the frame's parity)
struct Part61 {
    u8 m_00[4];
    Part61 *m_04; // the next
    Strip61 *m_08;
    void *m_0C[2];
    void *m_14[2];
    void *m_1C[2];
    void *m_24[2];
    u16 m_2C;   // the view it's in
    s8 m_2E[2]; // shown
    int m_30;
    s8 m_34;
};
struct View61 {
    u8 m_00[8];
    u16 m_08; // its number
    u8 m_0A[0x22];
    Part61 *m_2C;
};
extern "C" {
void WorldViewProject(void *a, int b, int c);
void WorldViewDrawGT3(View61 *v, void *p);
void WorldViewDrawGT4(View61 *v, void *p);
void WorldViewDrawFT3(View61 *v, void *p);
void WorldViewDrawFT4(View61 *v, void *p);
void WorldViewDrawSectors(View61 *v);
}

/* A view's strips drawn, with the Z averages' scales set from the far plane. */
void WorldViewDrawSectors(View61 *v) {
    int zsf3, zsf4;
    int far, a, b;
    int odd;
    Part61 *p;

    GTE_GET_ZSF(zsf3, zsf4);
    far = gFrustumFar >> 12;
    a = 0x8000000 / (far * 3 << 11);
    b = 0x8000000 / (far << 13);
    GTE_CTC2(a, 29);
    GTE_CTC2(b, 30);
    odd = v->m_08 & 1;
    for (p = v->m_2C; p != 0; p = p->m_04) {
        if (p->m_2C == v->m_08 && p->m_2E[odd]) {
            Strip61 *s = p->m_08;
            GTE_CTC2(s->m_18, 5);
            GTE_CTC2(s->m_1C, 6);
            GTE_CTC2(s->m_20, 7);
            WorldViewProject(s->m_08, p->m_30, p->m_34);
            if (p->m_0C[odd]) {
                WorldViewDrawFT3(v, p->m_0C[odd]);
            }
            if (p->m_14[odd]) {
                WorldViewDrawFT4(v, p->m_14[odd]);
            }
            if (p->m_1C[odd]) {
                WorldViewDrawGT3(v, p->m_1C[odd]);
            }
            if (p->m_24[odd]) {
                WorldViewDrawGT4(v, p->m_24[odd]);
            }
        }
    }
    GTE_SET_ZSF(zsf3, zsf4);
}

/* Whether v is in front of both planes, or of either. */
int TrackCamInZone(TrackCam *o, Vector3 *v) {
    if (o->m_either == 0) {
        if (VecDotFix(&o->m_n0, v) + o->m_d0 < 0 || VecDotFix(&o->m_n1, v) + o->m_d1 < 0) {
            return 0;
        }
    } else {
        if (VecDotFix(&o->m_n0, v) + o->m_d0 < 0 && VecDotFix(&o->m_n1, v) + o->m_d1 < 0) {
            return 0;
        }
    }
    return 1;
}

static inline void SetVec61(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// Where the camera looks from, set
static inline void SetLook61(Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    gTrackCamEyeX = x;
    gTrackCamEyeY = y;
    gTrackCamEyeZ = z;
}

static inline void VecCopyL61(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A plane entered: its easing in set up from the camera's move and where it
 * looks from, or the camera put there at once. */
void TrackCamEnter(TrackCam *o) {
    Vector3 r;

    gTrackCamFrames = 0;
    gTrackCamLensFrom = gTrackCamLens;
    if (o->m_flags & 1) {
        Vector3 b, a, c, d, e, f;
        int n = o->m_easeTime;
        int n2 = n * n;
        int n3 = n2 * n;
        Vector3 *pb = &b;

        o->m_flags |= 0x20;
        VecMulTo(&a, VEC61(gTrackCamMoveX), n);
        VecShlTo(&c, VEC61(gTrackCamEyeX), 1);
        VecAddTo(pb, &a, &c);
        VecShlTo(&d, &o->m_pos, 1);
        VecSubTo(&r, pb, &d);
        VecCopyL61(VEC61(gTrackCamCubicX), &r);
        VecDiv(VEC61(gTrackCamCubicX), n3 >> 8);
        VecMulTo(&a, &o->m_pos, 3);
        VecMulTo(&e, VEC61(gTrackCamMoveX), o->m_easeTime);
        VecShlTo(&c, &e, 1);
        VecSubTo(pb, &a, &c);
        VecMulTo(&f, VEC61(gTrackCamEyeX), 3);
        VecSubTo(&r, pb, &f);
        VecCopyL61(VEC61(gTrackCamQuadX), &r);
        VecDiv(VEC61(gTrackCamQuadX), n2);
        VecCopyL61(VEC61(gTrackCamLinearX), VEC61(gTrackCamMoveX));
        VecCopyL61(VEC61(gTrackCamStartX), VEC61(gTrackCamEyeX));
    } else {
        SetVec61(&r, 0, 0, 0);
        gTrackCamLens = o->m_lensMax;
        o->m_flags &= ~0x20;
        VecCopyL61(VEC61(gTrackCamMoveX), &r);
        VecCopyL61(VEC61(gTrackCamEyeX), &o->m_pos);
    }
}

// And read
static inline void GetLook61(int *d) {
    int x = gTrackCamEyeX;
    int y = gTrackCamEyeY;
    int z = gTrackCamEyeZ;

    d[0] = x;
    d[1] = y;
    d[2] = z;
}

static inline void RotX61(MATRIX *m, int c, int s) {
    m->m[0][0] = 0x1000;
    m->m[1][0] = 0;
    m->m[0][1] = 0;
    m->m[2][0] = 0;
    m->m[0][2] = 0;
    m->m[2][2] = c;
    m->m[1][1] = c;
    m->m[1][2] = -s;
    m->m[2][1] = s;
}

static inline void RotY61(MATRIX *m, int a) {
    int cs = gSinCosTable[a & 0xFFF][1];
    int sn = gSinCosTable[a & 0xFFF][0];

    m->m[0][2] = sn;
    m->m[1][1] = 0x1000;
    m->m[1][0] = 0;
    m->m[0][1] = 0;
    m->m[2][1] = 0;
    m->m[1][2] = 0;
    m->m[2][2] = cs;
    m->m[0][0] = cs;
    m->m[2][0] = -sn;
}

static inline void RotZ61(MATRIX *m, int a) {
    int cs = gSinCosTable[a & 0xFFF][1];
    int sn = gSinCosTable[a & 0xFFF][0];

    m->m[2][2] = 0x1000;
    m->m[2][0] = 0;
    m->m[0][2] = 0;
    m->m[2][1] = 0;
    m->m[1][2] = 0;
    m->m[1][1] = cs;
    m->m[0][0] = cs;
    m->m[0][1] = -sn;
    m->m[1][0] = sn;
}

// The camera turned by r: its matrix and translation
static inline void Apply61(Camera *c, MATRIX *r) {
    MATRIX t;

    MatMul(r, &c->m_00, &t);
    VecRotateGte((Vector3 *)c->m_00.t, (Vector3 *)t.t);
    VecAdd((Vector3 *)t.t, (Vector3 *)r->t);
    c->m_00 = t;
}

// For TrackCamUpdate: the lean d of the way through the zone's turn, the turn's
// span, and the turn at a sine along it. As inlines GCC gives the original's
// registers; written in place, 19 off.
static inline int Lean61(TrackCam *o, int d, int span) {
    return (o->m_rollMax - o->m_rollMin) * d / span;
}

static inline int Span61(TrackCam *o) {
    return o->m_yawMax - o->m_yawMin;
}

static inline int Step61(TrackCam *o, int span, int s) {
    return o->m_yawMin + (span * (s + 0x1000) >> 13);
}

// The camera along its path (Group 5, wave 6; docs/matching/issue-62-langimg-chunk61.md)
void TrackCamUpdate(TrackCam *o, Camera *c, void *m, RaceEntry *b, Vector3 *v, CModuleMr3 *g) {
    Vector3 old = *VEC61(gTrackCamEyeX);
    int f;

    SetLook61(&o->m_pos);
    if (o->m_flags & 1) {
        if (gTrackCamFrames < o->m_easeTime) {
            Vector3 a, t;
            int n2 = gTrackCamFrames * gTrackCamFrames;

            a.vx = gTrackCamCubicX;
            a.vy = gTrackCamCubicY;
            a.vz = gTrackCamCubicZ;
            VecMul(&a, n2 * gTrackCamFrames >> 8);
            VecMulTo(&t, VEC61(gTrackCamQuadX), n2);
            VecAdd(&a, &t);
            VecMulTo(&t, VEC61(gTrackCamLinearX), gTrackCamFrames);
            VecAdd(&a, &t);
            VecAdd(&a, VEC61(gTrackCamStartX));
            gTrackCamEyeX = a.vx;
            gTrackCamEyeY = a.vy;
            gTrackCamEyeZ = a.vz;
        } else {
            o->m_flags &= ~0x20;
        }
    }
    GetLook61((int *)&c->m_pos);
    gTrackCamMoveX = gTrackCamEyeX;
    gTrackCamMoveY = gTrackCamEyeY;
    gTrackCamMoveZ = gTrackCamEyeZ;
    VecSub(VEC61(gTrackCamMoveX), VEC61(gTrackCamLastX));
    gTrackCamLastX = gTrackCamEyeX;
    gTrackCamLastY = gTrackCamEyeY;
    gTrackCamLastZ = gTrackCamEyeZ;
    if (o->m_mode == 0 || o->m_mode == 4) {
        Vector3 d = *v;
        int ang;

        VecSub(&d, VEC61(gTrackCamEyeX));
        ang = ratan2(0x5000, VecLength(&d));
        if (o->m_flags & 1) {
            if (gTrackCamFrames < o->m_easeTime) {
                ang = (ang * gTrackCamFrames + gTrackCamLens * (o->m_easeTime - gTrackCamFrames)) /
                      o->m_easeTime;
            } else {
                ang = gTrackCamLens;
            }
        } else if (o->m_mode == 4) {
            ang = gTrackCamLens + (ang - gTrackCamLens) / o->m_lensLag;
        }
        if (o->m_lensMax < ang) {
            gTrackCamLens = o->m_lensMax;
        } else {
            gTrackCamLens = ang;
        }
    } else if (o->m_flags & 1) {
        if (gTrackCamLens > o->m_lensMax || o->m_easeTime < gTrackCamFrames) {
            gTrackCamLens = o->m_lensMax;
        } else {
            gTrackCamLens = (o->m_lensMax * gTrackCamFrames +
                             gTrackCamLensFrom * (o->m_easeTime - gTrackCamFrames)) /
                            o->m_easeTime;
        }
    } else {
        gTrackCamLens = o->m_lensMax;
    }
    if (gTrackCamLens < 100) {
        gTrackCamLens = 100;
    }
    switch (o->m_mode) {
    case 0:
    case 1:
    case 4: {
        Vector3 d = *v;
        Vector3 x, up, one;

        d.vy += 0x1000;
        VecSub(&d, &c->m_pos);
        SetVec61(&up, 0, 0x1000, 0);
        VecCrossFix(&x, &up, &d);
        VecCrossFix(&up, &d, &x);
        VecSetLength(&x, 13);
        VecSetLength(&up, 13);
        VecSetLength(&d, 13);
        SetVec61(&one, 1, 1, 1);
        VecAdd(&x, &one);
        SetVec61(&one, 1, 1, 1);
        VecAdd(&up, &one);
        SetVec61(&one, 1, 1, 1);
        VecAdd(&d, &one);
        VecShr(&x, 1);
        VecShr(&up, 1);
        VecShr(&d, 1);
        c->m_00.m[0][0] = x.vx;
        c->m_00.m[1][0] = x.vy;
        c->m_00.m[2][0] = x.vz;
        c->m_00.m[0][1] = up.vx;
        c->m_00.m[1][1] = up.vy;
        c->m_00.m[2][1] = up.vz;
        c->m_00.m[0][2] = d.vx;
        c->m_00.m[1][2] = d.vy;
        c->m_00.m[2][2] = d.vz;
        MatInvert(&c->m_00);
        break;
    }
    case 2: {
        Vector3 d = *v;
        MATRIX r;
        int span, len;

        d.vy += 0x1000;
        VecSub(&d, &c->m_pos);
        VecNormalize(&d);
        span = Span61(o);
        len = MathSqrt(d.vx * d.vx + d.vz * d.vz);
        if (len) {
            int ang, y;

            ang = Step61(o, span, gSinCosTable[(gTrackCamFrames * o->m_swing) & 0xFFF][0]);
            o->m_yaw = ang & 0xFFF;
            RotY61(&c->m_00, ang & 0xFFF);
            RotX61(&r, len, d.vy);
            Apply61(c, &r);
            if (!span) {
                y = o->m_rollMax;
            } else {
                y = Lean61(o, ang - o->m_yawMin, span) + o->m_rollMin;
            }
            RotZ61(&r, y);
            Apply61(c, &r);
        }
        break;
    }
    }
    c->m_00.t[0] = c->m_00.t[1] = c->m_00.t[2] = 0;
    f = D_800CA940 + D_800CA940 / 2;
    FrustumSetView((Frustum *)&gFrustumSmall, f, gTrackCamLens, 0x800, 0);
    FrustumSetView(gRace->m_49C, f, gTrackCamLens, 0x800, 0);
    gTrackCamFrames++;
    if (o->m_flags & 4) {
        b->m_325 = 1;
    } else {
        b->m_325 = 0;
    }
}
