#ifndef LANGIMG_FRUSTUM_H
#define LANGIMG_FRUSTUM_H

#include "common.h"
#include "langimg/camera.h"
#include "langimg/matrix.h"
#include "langimg/plane.h"

/* The view frustum (chunks 05-06): three planes from the far distance and
 * the field of view, set on a camera's lens, which culls spheres and points
 * and lists the ground cells its outline covers. Each player's view has one
 * (mr3.h's m_frustums, m_hudFrustums) and gFrustum is the world's, built by
 * frustum.cpp's static initializer. Frustum is a placeholder name. */

struct Sphere;
struct WorldCell; // world.h
struct WorldRow;  // world.h

// The frustum's planes' vectors: Vector3 with the empty constructor its
// constructor runs over their arrays (the original's loops)
struct FrustumVector : Vector3 {
  FrustumVector() {}
};

#define FRUSTUM_PLANE_COUNT 3   // its planes (left, front, right)
#define FRUSTUM_FRAME_NORMALS 5 // and with the top and bottom ones
#define FRUSTUM_OUTLINE_POINTS 9

// 0x184 bytes
struct Frustum {
  // Its planes (m_planes, m_normals; m_frameNormals has the top and bottom
  // ones after them)
  enum {
    PLANE_LEFT,  // a side, at the field of view
    PLANE_FRONT, // the eye's plane, facing back
    PLANE_RIGHT,
    PLANE_TOP, // m_frameNormals only
    PLANE_BOTTOM
  };
  // m_outline's points, by where they are in its own frame (z ahead)
  enum {
    OUTLINE_MID_LEFT, // at half of m_far, m_midHalfWidth wide
    OUTLINE_MID_RIGHT,
    OUTLINE_FAR_LEFT, // at m_far
    OUTLINE_FAR_RIGHT,
    OUTLINE_BACK_LEFT, // behind the eye
    OUTLINE_BACK_RIGHT,
    OUTLINE_FRONT,      // just ahead of the eye (never scanned)
    OUTLINE_CLOSE_LEFT, // at 3/4 of m_closeDist, m_closeHalfWidth wide
    OUTLINE_CLOSE_RIGHT
  };

  // Frustum::Setup's two arrays, an int per ground point (the mesh's) and per
  // cell (width * height), only for gFrustum; Frustum::ClearCells zeroes the
  // first (chunk_33, each frame). Nothing in chunk_03 reads them.
  int *m_pointMarks;
  int *m_cellMarks;
  int m_pointCount; // 0x08: their sizes
  int m_cellCount;
  u8 m_pad10[0xC];
  WorldRow **m_rows; // the ground's rows (world.h's World::m_rows)
  int m_gridWidth;   // the ground's cells across (x)
  int m_gridDepth;   // and along (z)
  // 0x28: where Frustum::ScanSpan lists the cells it covers (the caller's
  // visible lists, world.h's m_visA-m_visC): the first two triangles' in A, the
  // others' in B
  WorldCell **m_listA;
  WorldCell **m_listB;
  WorldCell **m_listC;
  // 0x34: the three planes' normals in its own frame (the two sides at the
  // field of view, and between them the eye's plane, facing back), which
  // Frustum::Transform turns into m_normals; then (0x58) the top and bottom
  // planes' normals (y down), at half the lens' vertical field of view
  // (CameraLens::Update's m_vFov), as chunk_65's view planes 3 and 4:
  // Frustum::Transform sets them, but they're never made planes
  FrustumVector m_frameNormals[FRUSTUM_FRAME_NORMALS];
  // 0x70: a point of each plane in its own frame (0, at the eye), placed by
  // Frustum::Transform
  FrustumVector m_framePoints[FRUSTUM_PLANE_COUNT];
  FrustumVector m_normals[FRUSTUM_PLANE_COUNT]; // 0x94: the planes' normals
  Plane *m_planes;                              // 0xB8: 3 planes
  u8 m_padBC[4];
  Vector3
      m_apex; // 0xC0: where its sides meet, m_apexDist behind the eye, placed
  Vector3 m_outline[FRUSTUM_OUTLINE_POINTS]; // 0xCC: an outline on the ground
                                             // (x, z)
  int m_apexDist; // 0x138: how far behind the eye its sides meet
                  // (m_eyeHalfWidth, the fov)
  int m_culling;
  int m_cullDist;
  int m_farHalfWidth;   // 0x144: its half-width at m_far (Frustum::SetView)
  int m_midHalfWidth;   // 0x148: and at half of m_far
  int m_closeHalfWidth; // 0x14C: its half-width at m_closeDist
                        // (Frustum::SetView)
  int m_halfFov;
  // 0x154: the near distance less m_eyeHalfWidth (Frustum::SetLens adds it
  // back), from m_baseNear scaled with m_far
  int m_nearMinusEye;
  // 0x158: Frustum::Setup's distance c (race.h's RaceSettings::m_viewClose,
  // units of 0x1000): the outline's last two points are at 3/4 of it,
  // m_closeHalfWidth wide, and m_far is at least past it
  int m_closeDist;
  int m_far;
  u8 m_pad160[4];
  int m_eyeHalfWidth; // 0x164: its half-width at the eye (Frustum::Setup)
  int m_farMax;
  int m_baseFarHalfWidth; // 0x16C: m_farHalfWidth as Frustum::Setup set it
  int m_distScale; // tan(m_halfFov) / tan(m_baseHalfFov) * m_farMax / m_far (8
                   // fraction bits)
  int m_baseHalfFov;
  int m_baseNear;      // 0x178: the near distance at m_farMax (Frustum::Setup),
                       // scaled with m_far
  int m_baseCloseDist; // 0x17C: m_closeDist as Frustum::Setup set it (never
                       // read)
  CameraLens *m_lens;

  // Its far and near distances and field of view written into the lens
  void SetLens(CameraLens *lens);
  // Its far distance (eased by the screen's size, within its range) and
  // half-angle, its frame and its planes from them; the models' depth scales
  // (CobjetList::ScaleModels, of that kind) from the far distance
  void SetView(int farDist, int halfFov, int otLength, int modelKind);
  // Its ranges and cell arrays, and three planes on its own normals
  void Setup(int pointCount, int cellCount, int farMax, int nearDist,
             int closeDist, int halfFovDegrees, int eyeHalfWidth,
             WorldRow **rows, int gridWidth, int gridDepth);
  void Free();
  void ClearCells();
  // Placed by the view's matrix: its planes and its outline on the ground
  void Transform(Matrix *view);
  // Whether v is inside its three planes (within margin of each, and its depth
  // past the front one at most maxDepth); that depth
  int Contains(Vector3 *v, int margin, int maxDepth, int *depth);
  // Culling on (its planes' normals as the GTE's light matrix) and off
  void CullBegin(int dist);
  void CullEnd();
  int SphereVisible(Vector3 *pos, int radius);
  // Frustum::SphereVisible for count spheres, stride bytes apart, into out
  void SpheresVisible(Sphere *spheres, int count, u8 *out, int stride);
  // The ground cells its outline covers, as six triangles
  void ScanGround(WorldCell **listA, WorldCell **listB, WorldCell **listC,
                  int *countA, int *countB, int *countC);
  int ScanTriangles(WorldCell **listA, WorldCell **listB, WorldCell **listC,
                    int *countA, int *countB, int *countC, Vector3 *tris,
                    int triCount);
  // A span of a triangle's rows between its edges xa and xb, their
  // slopes slopeA and slopeB
  void ScanSpan(int *xa, int slopeA, int *xb, int slopeB, struct TriSpan *span);

  Frustum();  // no arrays, its far distance 0x64000 (100 units of 0x1000)
  ~Frustum(); // its arrays freed
  // The cells' walk started (draw.cpp's inline)
  u16 *CullBegin(int dist, u16 *codes);
};

// A sphere: a position and a radius
struct Sphere {
  Vector3 m_pos;
  int m_radius;

  Sphere() {} // empty: ModelMesh::Part's array of them runs it
};

// The frustum's file's .sbss (chunk_03), in this order (gFrustum aligned to 8)
extern Frustum gFrustum; // the world's

#endif
