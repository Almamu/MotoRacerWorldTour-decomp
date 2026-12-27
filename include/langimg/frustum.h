#ifndef LANGIMG_FRUSTUM_H
#define LANGIMG_FRUSTUM_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/plane.h"

/* The view frustum (chunks 05-06): three planes from the far distance and
 * the field of view, set on a camera's lens, which culls spheres and points
 * and lists the ground cells its outline covers. Each player's view has one
 * (mr3.h's m_49C, m_7A4) and gFrustum is the world's, built by the first
 * FrustumStaticInit. Plain names: no class is known. */

extern "C" {

// 0x184 bytes
struct Frustum {
    int *m_00;
    int *m_04;
    int m_08;
    int m_0C;
    u8 m_10[0xC];
    int m_1C;
    int m_20;
    int m_24;
    int m_28; // 0x28: counts FrustumScanSpan adds to
    int m_2C;
    int m_30;
    Vector3 m_34; // 0x34: its frame's three axes and three points
    Vector3 m_40;
    Vector3 m_4C;
    Vector3 m_58;
    Vector3 m_64;
    Vector3 m_70;
    Vector3 m_7C;
    Vector3 m_88;
    Vector3 m_normals[3]; // 0x94: the planes' normals
    Plane *m_planes;      // 0xB8: 3 planes
    u8 m_BC[4];
    Vector3 m_C0;
    Vector3 m_outline[9]; // 0xCC: an outline on the ground (x, z)
    int m_138;
    int m_culling;
    int m_cullDist;
    int m_farHalfWidth; // 0x144: its half-width at m_far (FrustumSetView)
    int m_midHalfWidth; // 0x148: and at half of m_far
    int m_14C;
    int m_halfFov;
    int m_154;
    int m_158;
    int m_far;
    u8 m_160[4];
    int m_164;
    int m_farMax;
    int m_baseFarHalfWidth; // 0x16C: m_farHalfWidth as FrustumSetup set it
    int m_170;
    int m_baseHalfFov;
    int m_baseNear; // 0x178: the near distance at m_farMax (FrustumSetup), scaled with m_far
    int m_17C;
    CameraLens *m_lens;
};

// A sphere: a position and a radius
struct Sphere {
    Vector3 m_pos;
    int m_radius;
};

// The frustum's file's .sbss (chunk_03), in this order (gFrustum aligned to 8)
extern int gFrustumRefs; // FrustumStaticInit's users
extern Frustum gFrustum; // the world's
// gFrustum's m_15C, m_far, m_168 and m_baseHalfFov, as other chunks read them
extern int gFrustumFar, D_800CA940, D_800CA948, D_800CA94C;
// gFrustum declared small (an int), so its address is one la
extern int gFrustumSmall asm("gFrustum");

Frustum *FrustumInit(Frustum *r);
void FrustumDelete(Frustum *r, int flags);
// Its far and near distances and field of view written into the lens
void FrustumSetLens(Frustum *r, CameraLens *s);
// Its far distance a (eased by the screen's size, within its range) and
// half-angle b, its frame and its planes from them
void FrustumSetView(Frustum *r, int a, int b, int c, int d);
// Its ranges and cell arrays, and three planes on its own normals
void FrustumSetup(Frustum *r, int n0, int n1, int a, int b, int c, int d, int e, int f, int g,
                  int h);
void FrustumFree(Frustum *r);
void FrustumClearCells(Frustum *r);
// Placed by the view's matrix: its planes and its outline on the ground
void FrustumTransform(Frustum *r, MATRIX *m);
// Whether v is inside its three planes; its depth past the front one
int FrustumContains(Frustum *r, Vector3 *v, int lo, int hi, int *depth);
// Culling on (its planes' normals as the GTE's light matrix) and off
void FrustumCullBegin(Frustum *r, int dist);
void FrustumCullEnd(Frustum *r);
int FrustumSphereVisible(Frustum *r, Vector3 *p, int radius);
// FrustumSphereVisible for n spheres, stride bytes apart, into out
void FrustumSpheresVisible(Frustum *r, Sphere *s, int n, u8 *out, int stride);
// The ground cells its outline covers, as six triangles
void FrustumScanGround(Frustum *r, int a, int b, int c, int *d, int *e, int *f);
int FrustumScanTriangles(Frustum *r, int a, int b, int c, int *pa, int *pb, int *pc, Vector3 *tris,
                         int n);
// gFrustum built by the first user, destroyed by the last
void FrustumStaticInit(void);
void FrustumStaticFini(void);
}

#endif
