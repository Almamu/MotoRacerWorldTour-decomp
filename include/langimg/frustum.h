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
    // FrustumSetup's two arrays, an int per ground point (the mesh's) and per cell (width *
    // height), only for gFrustum; FrustumClearCells zeroes the first (chunk_33, each frame).
    // Nothing in chunk_03 reads them.
    int *m_pointMarks;
    int *m_cellMarks;
    int m_pointCount; // 0x08: their sizes
    int m_cellCount;
    u8 m_10[0xC];
    int m_rows;      // the ground's rows (world.h's World::m_rows)
    int m_gridWidth; // the ground's cells across (x)
    int m_gridDepth; // and along (z)
    // 0x28: where FrustumScanSpan lists the cells it covers (the caller's visible lists,
    // world.h's m_visA-m_visC): the first two triangles' in A, the others' in B
    int m_listA;
    int m_listB;
    int m_listC;
    // 0x34: the three planes' normals in its own frame (the two sides at the field of view,
    // and between them the eye's plane, facing back), which FrustumTransform turns into m_normals
    Vector3 m_planeNormal0;
    Vector3 m_planeNormal1;
    Vector3 m_planeNormal2;
    // 0x58: the top and bottom planes' normals (y down), at half the lens' vertical field of
    // view (LensUpdate's m_38), as chunk_65's view planes 3 and 4; FrustumTransform sets them,
    // but they're never made planes
    Vector3 m_topNormal;
    Vector3 m_bottomNormal;
    // 0x70: a point of each plane in its own frame (0, at the eye), placed by FrustumTransform
    Vector3 m_planePoint0;
    Vector3 m_planePoint1;
    Vector3 m_planePoint2;
    Vector3 m_normals[3]; // 0x94: the planes' normals
    Plane *m_planes;      // 0xB8: 3 planes
    u8 m_BC[4];
    Vector3 m_apex;       // 0xC0: where its sides meet, m_apexDist behind the eye, placed
    Vector3 m_outline[9]; // 0xCC: an outline on the ground (x, z)
    int m_apexDist;       // 0x138: how far behind the eye its sides meet (m_eyeHalfWidth, the fov)
    int m_culling;
    int m_cullDist;
    int m_farHalfWidth;   // 0x144: its half-width at m_far (FrustumSetView)
    int m_midHalfWidth;   // 0x148: and at half of m_far
    int m_closeHalfWidth; // 0x14C: its half-width at m_closeDist (FrustumSetView)
    int m_halfFov;
    // 0x154: the near distance less m_eyeHalfWidth (FrustumSetLens adds it back), from
    // m_baseNear scaled with m_far
    int m_nearMinusEye;
    // 0x158: FrustumSetup's distance c (race.h's m_50C, units of 0x1000): the outline's last
    // two points are at 3/4 of it, m_closeHalfWidth wide, and m_far is at least past it
    int m_closeDist;
    int m_far;
    u8 m_160[4];
    int m_eyeHalfWidth; // 0x164: its half-width at the eye (FrustumSetup)
    int m_farMax;
    int m_baseFarHalfWidth; // 0x16C: m_farHalfWidth as FrustumSetup set it
    int m_distScale; // tan(m_halfFov) / tan(m_baseHalfFov) * m_farMax / m_far (8 fraction bits)
    int m_baseHalfFov;
    int m_baseNear;      // 0x178: the near distance at m_farMax (FrustumSetup), scaled with m_far
    int m_baseCloseDist; // 0x17C: m_closeDist as FrustumSetup set it (never read)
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
// gFrustum's m_far, m_farMax, m_distScale and m_baseHalfFov, as other chunks read them
extern int gFrustumFar, gFrustumFarMax, gFrustumDistScale, gFrustumBaseHalfFov;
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
