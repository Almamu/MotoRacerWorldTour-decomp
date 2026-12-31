#include "langimg/frustum.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "langimg/collision.h"
#include "langimg/dashboard.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/particle.h"
#include "langimg/picture.h"
#include "langimg/race.h"
#include "langimg/racepanel.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/sprite.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgpu.h>
#include <libgte.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

/* The frustum (Frustum): set on a lens and a view, its cells' grids and
 * ground triangles scanned, spheres culled, then its static initializer and
 * finalizer (gFrustum); GCC 2.91.66, -G5956, -fconserve-space, split
 * addresses, -fmove-all-movables -fwritable-strings. The last of the old
 * chunk_03's tail to chunk_06's head's files (cobjettext.cpp, seq.cpp,
 * dashboard.cpp, collision.cpp, track.cpp, then this one), whose families run
 * across the old 8 KB cuts (Seq::Start/Seq::Step, Track::HasGates/Track::Reset,
 * Frustum::SetView/Frustum::Setup; docs/source_files.md,
 * docs/matching/issue-7-langimg-chunk06.md). */

Frustum::Frustum() {
  m_gridDepth = m_gridWidth = -1;
  m_pointMarks = 0;
  m_cellMarks = 0;
  m_pointCount = 0;
  m_cellCount = 0;
  m_planes = 0;
  m_far = 100 * ONE;
  m_rows = 0;
  m_lens = 0;
}

Frustum::~Frustum() { Free(); }

/* The frustum set on a camera's lens: its far and near distances and field of
 * view written into it. */
void Frustum::SetLens(CameraLens *lens) {
  m_lens = lens;
  if (lens) {
    lens->m_baseFov = m_baseHalfFov * 2;
    m_lens->m_fov = m_halfFov * 2;
    m_lens->m_far = m_far > ONE ? m_far >> 12 : m_far;
    m_lens->m_near = m_nearMinusEye + m_eyeHalfWidth > ONE
                         ? (m_nearMinusEye + m_eyeHalfWidth) >> 12
                         : m_nearMinusEye + m_eyeHalfWidth;
  }
}

/* A frustum's view set up: its distance farDist (eased by the screen's size and
 * kept within the frustum's range), its angle halfFov, its frame and the
 * planes' values from them. */
void Frustum::SetView(int farDist, int halfFov, int otLength, int modelKind) {
  Vector3 apex;
  int unusedPair[2] UNUSED; // never used, but it has its 8 bytes in the frame,
                            // as in the original
  int viewFar = farDist;
  int curFar;

  if (gRace && !gRace->m_fixedFar) {
    u32 load = gWorldViews[1].m_load;
    int farMax;

    if (load < gWorldViews[0].m_load) {
      load = gWorldViews[0].m_load;
    }
    if (load == WORLD_VIEW_LOAD_ALL) {
      load = 0x80;
    } else if (load) {
      int scale = 0x10000 / (int)load;

      if (scale < 0x40) {
        load = 0x40;
      } else if (scale <= 0x200) {
        load = scale;
      } else {
        load = 0x200;
      }
    } else {
      load = 0x100;
    }
    viewFar = (farDist + MulDiv64(farDist, load, 0x100)) / 2;
    viewFar =
        CLAMP(viewFar, ((m_closeDist + m_eyeHalfWidth * 3) << 12) + 20 * ONE,
              m_farMax + m_farMax / 2);
    farMax = m_farMax;
    if (gRace->m_replaying) {
      viewFar = CLAMP(viewFar, farMax / 2, farMax + farMax / 2);
    } else if (gRace->m_race->m_mode == Race::MODE_RACE_2P) {
      if (!gGameState.m_settings.m_splitMode) {
        viewFar = CLAMP(viewFar, farMax / 3, farMax * 3 / 4);
      } else {
        // The same clamp as below, written another way: the
        // original has two copies of its first half
        int clamped;

        if (viewFar >= farMax / 2) {
          if ((farMax * 2) >> 1 < viewFar) {
            clamped = (farMax * 2) >> 1;
          } else {
            clamped = viewFar;
          }
        } else {
          clamped = farMax / 2;
        }
        viewFar = clamped;
      }
    } else {
      int clamped;

      if (viewFar < farMax / 2) {
        clamped = farMax / 2;
      } else if ((farMax * 2) >> 1 < viewFar) {
        clamped = (farMax * 2) >> 1;
      } else {
        clamped = viewFar;
      }
      viewFar = clamped;
    }
  }
  if (m_halfFov == halfFov && viewFar == m_far) {
    return;
  }
  m_halfFov = halfFov;
  if (m_far != viewFar) {
    m_far = viewFar;
    if (gFarScaledObjects) {
      gFarScaledObjects->ScaleModels(gModels, viewFar >> 12, otLength,
                                     modelKind);
    }
  }
  curFar = m_far;
  m_nearMinusEye = curFar * m_baseNear / m_farMax - m_eyeHalfWidth;
  m_apexDist =
      (m_eyeHalfWidth << 13) / rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][0];
  apex.Set(0, 0, -m_apexDist << 12);
  m_farHalfWidth =
      MULSHIFT(m_far, (int)gTanTable[halfFov & (DEGREES(360) - 1)], 12);
  m_midHalfWidth =
      MULSHIFT(curFar / 2, (int)gTanTable[halfFov & (DEGREES(360) - 1)], 12);
  m_closeHalfWidth = MULSHIFT(m_closeDist << 12,
                              (int)gTanTable[halfFov & (DEGREES(360) - 1)], 12);
  m_distScale = (gTanTable[halfFov & (DEGREES(360) - 1)] << 8) /
                gTanTable[m_baseHalfFov & (DEGREES(360) - 1)] * m_farMax /
                viewFar;
  m_frameNormals[Frustum::PLANE_LEFT].Set(
      -rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][1] << 14, 0,
      -rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][0] << 14);
  m_frameNormals[Frustum::PLANE_FRONT].Set(0, 0, -(ONE << 14));
  m_frameNormals[Frustum::PLANE_RIGHT].Set(
      rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][1] << 14, 0,
      -rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][0] << 14);
  if (m_lens) {
    if (!gRace || !gWidescreen) {
      m_lens->m_aspectScale = ONE;
    } else {
      m_lens->m_aspectScale = FIXED(4.0 / 3); // widescreen
    }
    SetLens(m_lens);
  }
}

/* The old chunk_06's head, from Frustum::Setup to the file's static
 * initializer and finalizer (its tail is the particles' file, chunk_07).
 * (docs/matching/issue-7-langimg- chunk06.md) */

// A span of a triangle for Frustum::ScanSpan: its height and first row, which
// half, and the frustum's values it needs
struct TriSpan {
  int m_h;
  int m_unused04[4]; // never set or read (its place keeps m_z at 0x14, as the
                     // original's frame)
  int m_z;
  int m_up;
  int m_nx;
  int m_nz;
  int m_d;
  int m_k;
  int m_apexDist;
  int m_cx;
  int m_cz;
  int m_closeDist;
  int m_nearMinusEye;
  int m_far;
  int m_count;
};

/* A frustum set up: its ranges and arrays, three planes on its own normals,
 * its frame from the angle m_halfFov. */
void Frustum::Setup(int pointCount, int cellCount, int farMax, int nearDist,
                    int closeDist, int halfFovDegrees, int eyeHalfWidth,
                    WorldRow **rows, int gridWidth, int gridDepth) {
  Plane *planes, *plane;
  int i, j;

  m_farMax = farMax << 12;
  m_eyeHalfWidth = eyeHalfWidth;
  m_closeDist = closeDist;
  m_baseCloseDist = closeDist;
  m_nearMinusEye = nearDist - eyeHalfWidth;
  m_baseNear = nearDist;
  m_baseHalfFov = DEGREES(halfFovDegrees);
  SetView(farMax << 12, m_baseHalfFov, 0x800, 0);
  m_baseFarHalfWidth = m_farHalfWidth;
  Free();
  m_pointCount = pointCount;
  m_cellCount = cellCount;
  if (pointCount) {
    m_pointMarks = new int[pointCount];
  }
  if (m_cellCount) {
    m_cellMarks = new int[m_cellCount];
  }
  m_rows = rows;
  m_gridWidth = gridWidth;
  m_gridDepth = gridDepth;
  ClearCells();
  plane = planes = new Plane[FRUSTUM_PLANE_COUNT];
  i = FRUSTUM_PLANE_COUNT - 1;
  do {
    plane->Init();
    plane++;
  } while (--i != -1);
  m_planes = planes;
  for (j = 0; j < FRUSTUM_PLANE_COUNT; j++) {
    m_planes[j].m_n = &m_normals[j];
  }
  m_frameNormals[Frustum::PLANE_LEFT].Set(
      -rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][1] << 14, 0,
      -rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][0] << 14);
  m_frameNormals[Frustum::PLANE_FRONT].Set(0, 0, -(ONE << 14));
  m_frameNormals[Frustum::PLANE_RIGHT].Set(
      rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][1] << 14, 0,
      -rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][0] << 14);
  m_framePoints[Frustum::PLANE_LEFT].Set(0, 0, 0);
  m_framePoints[Frustum::PLANE_FRONT].Set(0, 0, 0);
  m_framePoints[Frustum::PLANE_RIGHT].Set(0, 0, 0);
}

/* The frustum's arrays freed. */
void Frustum::Free() {
  if (m_pointMarks) {
    delete[] m_pointMarks;
    m_pointMarks = 0;
  }
  if (m_cellMarks) {
    delete[] m_cellMarks;
    m_cellMarks = 0;
  }
  if (m_planes) {
    delete[] m_planes;
    m_planes = 0;
  }
}

void Frustum::ClearCells() {
  if (m_pointCount) {
    memset(m_pointMarks, 0, m_pointCount * sizeof(*m_pointMarks));
  }
}

/* The frustum placed by a matrix: its side axes from its slot's angle, its
 * planes' normals and distances, and its outline's ten points, each
 * rotated, then moved by the translation. */
void Frustum::Transform(Matrix *view) {
  Vector3 planePoint;
  Vector3 midLeft, midRight, farLeft, farRight, backLeft, backRight, closeLeft,
      closeRight, apex, front;
  volatile int unusedWord UNUSED; // never used: its 4 bytes come before the
                                  // spill slot, as in the original
  Plane *plane;
  int i;
  int backDist, halfWidth;

  if (m_lens) {
    int halfVFov = (m_lens->m_vFov / 2) & (DEGREES(360) - 1);

    m_frameNormals[Frustum::PLANE_TOP].Set(0, -rcossin_tbl[halfVFov][1] << 14,
                                           -rcossin_tbl[halfVFov][0] << 14);
    m_frameNormals[Frustum::PLANE_BOTTOM].Set(0, rcossin_tbl[halfVFov][1] << 14,
                                              -rcossin_tbl[halfVFov][0] << 14);
  }
  GTE_SET_RT_V(view);
  plane = m_planes;
  for (i = 0; i < FRUSTUM_PLANE_COUNT; i++, plane++) {
    Vector3 *pointRef = &planePoint;

    m_frameNormals[i].RotateGte(plane->m_n);
    m_framePoints[i].RotateGte(pointRef);
    *pointRef += *view->Trans();
    plane->m_d = -(MULSHIFT(plane->m_n->vx, planePoint.vx, 26) +
                   MULSHIFT(plane->m_n->vy, planePoint.vy, 26) +
                   MULSHIFT(plane->m_n->vz, planePoint.vz, 26));
  }
  m_apexDist =
      (m_eyeHalfWidth << 13) / rcossin_tbl[m_halfFov & (DEGREES(360) - 1)][0];
  apex.Set(0, 0, -m_apexDist << 12);
  backDist = halfWidth = m_eyeHalfWidth * ONE;
  if (gRace && !(gRace->m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
      gGameState.m_track != 0x10 && gGameState.m_track != 8) {
    backDist = halfWidth + (halfWidth >> 1);
  }
  farLeft.vy = farRight.vy = midRight.vy = midLeft.vy = 0;
  backLeft.vx = -halfWidth;
  backRight.vx = halfWidth;
  backLeft.vy = backRight.vy = 0;
  backLeft.vz = backRight.vz = -backDist;
  front.vx = front.vy = 0;
  front.vz = halfWidth;
  midRight.vx = m_midHalfWidth + halfWidth;
  midLeft.vx = -midRight.vx;
  midRight.vz = midLeft.vz = m_far / 2;
  farLeft.vx = -m_midHalfWidth / 2 - halfWidth;
  farRight.vx = -farLeft.vx;
  farLeft.vz = farRight.vz = m_far;
  closeRight.vx = m_closeHalfWidth + halfWidth / 4 * 5;
  closeLeft.vx = -closeRight.vx;
  closeRight.vy = closeLeft.vy = 0;
  closeRight.vz = closeLeft.vz = m_closeDist * 3 << 10;
  apex.RotateGte(&m_apex);
  m_apex += *view->Trans();
  midLeft.RotateGte(&m_outline[Frustum::OUTLINE_MID_LEFT]);
  m_outline[Frustum::OUTLINE_MID_LEFT] += *view->Trans();
  midRight.RotateGte(&m_outline[Frustum::OUTLINE_MID_RIGHT]);
  m_outline[Frustum::OUTLINE_MID_RIGHT] += *view->Trans();
  farLeft.RotateGte(&m_outline[Frustum::OUTLINE_FAR_LEFT]);
  m_outline[Frustum::OUTLINE_FAR_LEFT] += *view->Trans();
  farRight.RotateGte(&m_outline[Frustum::OUTLINE_FAR_RIGHT]);
  m_outline[Frustum::OUTLINE_FAR_RIGHT] += *view->Trans();
  backLeft.RotateGte(&m_outline[Frustum::OUTLINE_BACK_LEFT]);
  m_outline[Frustum::OUTLINE_BACK_LEFT] += *view->Trans();
  backRight.RotateGte(&m_outline[Frustum::OUTLINE_BACK_RIGHT]);
  m_outline[Frustum::OUTLINE_BACK_RIGHT] += *view->Trans();
  front.RotateGte(&m_outline[Frustum::OUTLINE_FRONT]);
  m_outline[Frustum::OUTLINE_FRONT] += *view->Trans();
  closeLeft.RotateGte(&m_outline[Frustum::OUTLINE_CLOSE_LEFT]);
  m_outline[Frustum::OUTLINE_CLOSE_LEFT] += *view->Trans();
  closeRight.RotateGte(&m_outline[Frustum::OUTLINE_CLOSE_RIGHT]);
  m_outline[Frustum::OUTLINE_CLOSE_RIGHT] += *view->Trans();
}

/* Whether v is inside the frustum's three planes; its depth past the
 * second. */
int Frustum::Contains(Vector3 *pos, int margin, int maxDepth, int *depth) {
  int inside = 1;
  int i;

  for (i = 0; i < FRUSTUM_PLANE_COUNT; i++) {
    int dist = m_planes[i].Dist(pos);

    if (margin < dist) {
      inside = 0;
      break;
    }
    if (i == Frustum::PLANE_FRONT) {
      *depth = -dist;
      if (maxDepth < -dist) {
        inside = 0;
        break;
      }
    }
  }
  return inside;
}

/* The frustum's distance (or its own), and its planes' normals as the
 * light matrix. */
void Frustum::CullBegin(int dist) {
  Matrix light;

  m_culling = 1;
  m_cullDist = dist ? dist >> 8 : m_far >> 8;
  light.m[0][0] = m_planes[0].m_n->vx >> 14;
  light.m[0][1] = m_planes[0].m_n->vy >> 14;
  light.m[0][2] = m_planes[0].m_n->vz >> 14;
  light.m[1][0] = m_planes[1].m_n->vx >> 14;
  light.m[1][1] = m_planes[1].m_n->vy >> 14;
  light.m[1][2] = m_planes[1].m_n->vz >> 14;
  light.m[2][0] = m_planes[2].m_n->vx >> 14;
  light.m[2][1] = m_planes[2].m_n->vy >> 14;
  light.m[2][2] = m_planes[2].m_n->vz >> 14;
  GTE_SET_LIGHT_M(&light);
}

void Frustum::CullEnd() { m_culling = 0; }

/* Whether a sphere is in front of the camera, in the light matrix's
 * frame. */
int Frustum::SphereVisible(Vector3 *pos, int radius) {
  int x = pos->vx;
  int y = pos->vy;
  int z = pos->vz;
  int visible;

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
  visible = x < radius && y < radius && z < radius;
  if (m_cullDist >= 0) {
    int inRange = 0;

    if (visible) {
      inRange = -y < m_cullDist + radius;
    }
    visible = inRange;
  }
  return visible;
}

/* Frustum::SphereVisible for count spheres, stride bytes apart. */
void Frustum::SpheresVisible(Sphere *spheres, int count, u8 *out, int stride) {
  for (; count; count--) {
    *out++ = SphereVisible(&spheres->m_pos, spheres->m_radius);
    spheres = (Sphere *)((u8 *)spheres + stride);
  }
}

/* The frustum's outline as six triangles on the ground, scaled down by
 * m_eyeHalfWidth, handed to Frustum::ScanTriangles with the other arguments. */
void Frustum::ScanGround(WorldCell **listA, WorldCell **listB,
                         WorldCell **listC, int *countA, int *countB,
                         int *countC) {
  Vector3 tris[6][3];
  int i = 18;

  while (i--) {
  }
  tris[0][0].vx = m_outline[Frustum::OUTLINE_BACK_LEFT].vx / m_eyeHalfWidth;
  tris[0][0].vz = m_outline[Frustum::OUTLINE_BACK_LEFT].vz / m_eyeHalfWidth;
  tris[0][1].vx = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vx / m_eyeHalfWidth;
  tris[0][1].vz = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vz / m_eyeHalfWidth;
  tris[0][2].vx = m_outline[Frustum::OUTLINE_BACK_RIGHT].vx / m_eyeHalfWidth;
  tris[0][2].vz = m_outline[Frustum::OUTLINE_BACK_RIGHT].vz / m_eyeHalfWidth;
  tris[1][0].vx = m_outline[Frustum::OUTLINE_BACK_LEFT].vx / m_eyeHalfWidth;
  tris[1][0].vz = m_outline[Frustum::OUTLINE_BACK_LEFT].vz / m_eyeHalfWidth;
  tris[1][1].vx = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vx / m_eyeHalfWidth;
  tris[1][1].vz = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vz / m_eyeHalfWidth;
  tris[1][2].vx = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vx / m_eyeHalfWidth;
  tris[1][2].vz = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vz / m_eyeHalfWidth;
  tris[2][0].vx = m_outline[Frustum::OUTLINE_MID_RIGHT].vx / m_eyeHalfWidth;
  tris[2][0].vz = m_outline[Frustum::OUTLINE_MID_RIGHT].vz / m_eyeHalfWidth;
  tris[2][1].vx = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vx / m_eyeHalfWidth;
  tris[2][1].vz = m_outline[Frustum::OUTLINE_CLOSE_RIGHT].vz / m_eyeHalfWidth;
  tris[2][2].vx = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vx / m_eyeHalfWidth;
  tris[2][2].vz = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vz / m_eyeHalfWidth;
  tris[3][0].vx = m_outline[Frustum::OUTLINE_MID_RIGHT].vx / m_eyeHalfWidth;
  tris[3][0].vz = m_outline[Frustum::OUTLINE_MID_RIGHT].vz / m_eyeHalfWidth;
  tris[3][1].vx = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vx / m_eyeHalfWidth;
  tris[3][1].vz = m_outline[Frustum::OUTLINE_CLOSE_LEFT].vz / m_eyeHalfWidth;
  tris[3][2].vx = m_outline[Frustum::OUTLINE_MID_LEFT].vx / m_eyeHalfWidth;
  tris[3][2].vz = m_outline[Frustum::OUTLINE_MID_LEFT].vz / m_eyeHalfWidth;
  tris[4][0].vx = m_outline[Frustum::OUTLINE_MID_RIGHT].vx / m_eyeHalfWidth;
  tris[4][0].vz = m_outline[Frustum::OUTLINE_MID_RIGHT].vz / m_eyeHalfWidth;
  tris[4][1].vx = m_outline[Frustum::OUTLINE_MID_LEFT].vx / m_eyeHalfWidth;
  tris[4][1].vz = m_outline[Frustum::OUTLINE_MID_LEFT].vz / m_eyeHalfWidth;
  tris[4][2].vx = m_outline[Frustum::OUTLINE_FAR_LEFT].vx / m_eyeHalfWidth;
  tris[4][2].vz = m_outline[Frustum::OUTLINE_FAR_LEFT].vz / m_eyeHalfWidth;
  tris[5][0].vx = m_outline[Frustum::OUTLINE_MID_RIGHT].vx / m_eyeHalfWidth;
  tris[5][0].vz = m_outline[Frustum::OUTLINE_MID_RIGHT].vz / m_eyeHalfWidth;
  tris[5][1].vx = m_outline[Frustum::OUTLINE_FAR_LEFT].vx / m_eyeHalfWidth;
  tris[5][1].vz = m_outline[Frustum::OUTLINE_FAR_LEFT].vz / m_eyeHalfWidth;
  tris[5][2].vx = m_outline[Frustum::OUTLINE_FAR_RIGHT].vx / m_eyeHalfWidth;
  tris[5][2].vz = m_outline[Frustum::OUTLINE_FAR_RIGHT].vz / m_eyeHalfWidth;
  ScanTriangles(listA, listB, listC, countA, countB, countC, &tris[0][0], 6);
}

/* zmax declared before the vertices, the cut's z0 - zmax in its own local
 * and the far half's cut its own local (cut) too
 * (docs/matching/issue-7-langimg-chunk06.md). The second half's edge start
 * (xb = x1) is set before its z: that order gives z0, z1 and z2 the
 * original's $s3, $s4 and $s2 (#1617). */
/* The frustum's ground triangles walked: each one's vertices turned so the
 * first is the farthest (z), cut at the frustum's last row, its two halves
 * handed to Frustum::ScanSpan with their edges' slopes (16.12, x per z); what
 * that adds to the frustum's lists (m_listA to m_listC) is counted into
 * *countA, *countB and *countC, and their sum returned. */
int Frustum::ScanTriangles(WorldCell **listA, WorldCell **listB,
                           WorldCell **listC, int *countA, int *countB,
                           int *countC, Vector3 *tris, int triCount) {
  TriSpan span;
  int xa, xb;
  int zmax;
  int x0, z0, x1, z1, x2, z2;
  int slopeA, slopeB;
  int height, z;
  WorldCell **startA, **startB, **startC;
  int total;

  m_listA = listA;
  m_listB = listB;
  m_listC = listC;
  zmax = (m_gridDepth - 1) << 12;
  *countA = 0;
  *countB = 0;
  *countC = 0;
  span.m_nx = m_planes[1].m_n->vx >> 14;
  span.m_nz = m_planes[1].m_n->vz >> 14;
  span.m_d = m_planes[1].m_d;
  span.m_k = m_eyeHalfWidth * span.m_nx;
  span.m_apexDist = m_apexDist;
  span.m_cx = m_apex.vx;
  span.m_cz = m_apex.vz;
  span.m_closeDist = m_closeDist;
  span.m_nearMinusEye = m_nearMinusEye;
  span.m_far = m_far >> 12;
  span.m_count = 2;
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
    startA = m_listA;
    startB = m_listB;
    startC = m_listC;
    while (z0 < z1 || z0 < z2) {
      int swapX = x0;
      int swapZ = z0;

      x0 = x1;
      x1 = x2;
      x2 = swapX;
      z0 = z1;
      z1 = z2;
      z2 = swapZ;
    }
    if (z1 >= z2) {
      if (z2 < z0 && zmax >= z2) {
        slopeA = ((x2 - x0) << 6) / (z2 - z0) << 6;
        xa = x0;
        height = z1 - z0;
        if (height < 0 && zmax >= z1) {
          if (height > -ONE) {
            slopeB = 0;
          } else {
            slopeB = ((x1 - x0) << 6) / height << 6;
          }
          z = z0;
          xb = x0;
          if (zmax < z) {
            z = zmax - z;
            if (height < -ONE) {
              xa += MULSHIFT(slopeA, z, 12);
              xb += MULSHIFT(slopeB, z, 12);
            }
            height -= z;
            z = zmax;
          }
          if (z1 < 0) {
            height -= z1;
          }
          span.m_h = height;
          span.m_z = z;
          span.m_up = 1;
          ScanSpan(&xa, slopeA, &xb, slopeB, &span);
        }
        height = z2 - z1;
        if (height < 0) {
          if (height > -ONE) {
            slopeB = 0;
          } else {
            slopeB = ((x2 - x1) << 6) / height << 6;
          }
          xb = x1;
          z = z1;
          if (zmax < z) {
            z = zmax - z;
            int cutA = zmax - z0;

            if (height < -ONE) {
              xa = x0 + MULSHIFT(slopeA, cutA, 12);
            }
            xb = x1 + MULSHIFT(slopeB, z, 12);
            height -= z;
            z = zmax;
          }
          if (z2 < 0) {
            height -= z2;
          }
          span.m_h = height;
          span.m_z = z;
          span.m_up = 0;
          ScanSpan(&xa, slopeA, &xb, slopeB, &span);
        }
      }
    } else if (z1 < z0 && zmax >= z1) {
      slopeB = ((x1 - x0) << 6) / (z1 - z0) << 6;
      height = z2 - z0;
      xb = x0;
      if (height < 0 && zmax >= z2) {
        if (height > -ONE / 2) {
          slopeA = 0;
        } else {
          slopeA = ((x2 - x0) << 6) / height << 6;
        }
        z = z0;
        xa = x0;
        if (zmax < z) {
          int cut = zmax - z;

          if (height < -ONE / 2) {
            xa += MULSHIFT(slopeA, cut, 12);
            xb += MULSHIFT(slopeB, cut, 12);
          }
          height -= cut;
          z = zmax;
        }
        if (z2 < 0) {
          height -= z2;
        }
        span.m_h = height;
        span.m_z = z;
        span.m_up = 1;
        ScanSpan(&xa, slopeA, &xb, slopeB, &span);
      }
      height = z1 - z2;
      if (height < 0) {
        if (height > -ONE / 2) {
          slopeA = 0;
        } else {
          slopeA = ((x1 - x2) << 6) / height << 6;
        }
        z = z2;
        xa = x2;
        if (zmax < z) {
          int cutA = z0 - zmax;

          z -= zmax;
          if (height < -ONE / 2) {
            xa = x2 - MULSHIFT(slopeA, z, 12);
            xb = x0 - MULSHIFT(slopeB, cutA, 12);
          }
          height -= z;
          z = zmax;
        }
        if (z1 < 0) {
          height -= z1;
        }
        span.m_h = height;
        span.m_z = z;
        span.m_up = 0;
        ScanSpan(&xa, slopeA, &xb, slopeB, &span);
      }
    }
    *countA += m_listA - startA;
    *countB += m_listB - startB;
    *countC += m_listC - startC;
    total = *countA + *countB + *countC;
    if (span.m_count) {
      span.m_count--;
    }
  } while (--triCount);
  return total;
}

/* The walk is written with gotos in the original's block order; the
 * walk's cell index is its own int after the cursor (so m_listC, the
 * second half-slope and the width take 0x34 to 0x3C). */
/* A triangle half's rows walked (Frustum::ScanTriangles): each row's span of
 * columns, xa to xb widened by half a slope each way and clipped to the
 * frustum's width, looked up in the row's run-length table (runs of cells,
 * gaps negative), and each cell in it not flagged yet (m_count's bit 15)
 * flagged and listed at m_listA (span->m_count set) or m_listB. xa and xb
 * are stepped by their slopes a row at a time, the last step a fraction when
 * the half ends mid-row (span->m_up). */

// Where a walk of a row's runs is
// (the row's fields copied at a WorldRow's offsets, m_n, m_base and m_runs,
// the walk's in the row's unused bytes)
struct RunCursor {
  u8 m_unused00; // never set or read (WorldRow's m_pad00)
  u8 m_n;
  u8 m_i;
  u8 m_left;
  u8 m_unused04; // never set or read
  s8 m_run;
  u16 m_base;
  s8 *m_runs;
  s8 *m_p;
};

void Frustum::ScanSpan(int *pxa, int slopeA, int *pxb, int slopeB,
                       TriSpan *span) {
  u8 buf[0x20];
  RunCursor cursor;
  int cellIndex;
  int xa, xb;
  int halfA, halfB;
  int width;
  WorldCell **listA, **listB;
  WorldCell **listC;
  WorldCell *cells;

  halfA = slopeA / 2;
  xa = *pxa;
  xb = *pxb;
  listA = m_listA;
  listB = m_listB;
  width = m_gridWidth << 12;
  cells = gRace->m_world->m_cells;
  cursor.m_runs = (s8 *)buf;
  listC = m_listC;
  if (halfA <= -0x2000 || halfA >= 0x2000) {
    halfA = 0;
  }
  halfB = slopeB / 2;
  if (halfB <= -0x2000 || halfB >= 0x2000) {
    halfB = 0;
  }
  if (span->m_h < 0) {
    do {
      if (span->m_z / ONE >= 0) {
        int x0 = xa;
        int x1;

        if (halfA != 0) {
          // Each widened pinned to the original's $a1: as pseudos they outrank
          // span->m_z
          // (loaded for the test above, kept for the row) for $v1
          register int widened asm("$5") = xa - halfA;

          if (widened < xa) {
            x0 = widened;
          }
        }
        if (x0 < width) {
          if (x0 < 0) {
            x0 = 0;
          }
          x1 = xb;
          if (halfB != 0) {
            register int widened asm("$5") = xb - halfB;

            if (xb < widened) {
              x1 = widened;
            }
          }
          x1 += ONE;
          if (x1 >= 0) {
            WorldRow **row;
            int count;
            WorldCell *cell;

            if (x1 >= width) {
              x1 = width;
            }
            // The row first, as the original, and in row itself: a pseudo of
            // its own outranks the columns' quotients' temporaries (and takes
            // $v0); in rp it gets the original's $a1 after them, and the index
            // is added first (addu $a1, $v0, $v1)
            row = (WorldRow **)(span->m_z / ONE);
            x0 /= ONE;
            x1 /= ONE;
            row = (WorldRow **)((int)row * 4 + (int)m_rows);
            count = x1 - x0;
            if (*row != 0) {
              // skip set first (sched keeps the copy above the constants, as
              // the original), seen before left (their order there too)
              int skip = x0;
              int filled = 0;
              int offset = -0x100;
              int seen = 0;
              int left = 0;
              int i = 1;
              int runCount;
              int *indexOut = &cellIndex;
              s8 *runPtr;
              // run pinned to $a1: skip inherits x0's preference for $a1 (x0 is
              // copied from the pinned t), and global alloc keeps it from run,
              // which then takes $a2 (the original's p) and rotates the walk's
              // registers
              register int run asm("$5");
              int start;
              int cellOffset;
              u8 nextRun;

              start = skip;
              cursor.m_n = (*row)->m_n;
              cursor.m_base = (*row)->m_base;
              cursor.m_runs = (*row)->m_runs;
              cellIndex = 0;
              runPtr = cursor.m_runs;
              runCount = cursor.m_n;
              run = *runPtr++;
              if (run >= 0) {
                goto pos;
              }
              run = -run;
              if (skip >= run) {
                goto consume;
              }
              if (i == runCount) {
                goto done;
              }
            gap:
              *indexOut = cursor.m_base + filled;
              offset = start - seen - run;
              left = *runPtr - 1;
              goto done;
            pos:
              if (skip < run) {
                goto hit;
              }
              filled += run;
            consume:
              skip -= run;
              seen += run;
              if (i >= runCount) {
                goto done;
              }
              run = *runPtr++;
              i++;
              if (run >= 0) {
                goto pos;
              }
              run = -run;
              if (skip >= run) {
                goto consume;
              }
              if (i != runCount) {
                goto gap;
              }
            done:
              nextRun = *(u8 *)runPtr;
              cellOffset = offset;
              cursor.m_p = runPtr;
              cursor.m_i = i;
              cursor.m_left = left;
              cursor.m_run = nextRun;
              if (cellOffset >= 0) {
                cell = &cells[cellIndex];
                goto sel;
              }
              goto chk;
            hit:
              runPtr--;
              i--;
              {
                // $v1 for the difference: with run a hard register dying
                // here, local alloc would put it in $a1
                register int rest asm("$3") = run - skip;

                offset = rest - 1;
              }
              left = offset;
              *indexOut = cursor.m_base + filled + skip;
              goto done;
            chk:
              if (cellIndex != -1) {
                cell = &cells[cellIndex];
              } else {
                cell = 0;
              }
            sel:
              if (cellOffset >= 0) {
                if (count < -offset) {
                  count = 0;
                }
                goto ok;
              } else {
                cellOffset = -offset;
                if (count >= cellOffset) {
                  count -= cellOffset;
                  goto ok;
                }
              }
            }
            count = 0;
          ok:
            if (count > 0) {
              int skipLeft;
              s8 run;
              u8 i, runCount, left;
              s8 *runPtr;
              int toListA;

              {
                int cellX = cell->m_x << 12;
                int normalX = span->m_nx;
                int cellWord = *(int *)cell;
                int normalZ = span->m_nz;

                MULSHIFT(cellX, normalZ, 12);
                MULSHIFT((cellWord >> 16) << 12, normalX, 12);
              }
              skipLeft = -1;
              run = cursor.m_run;
              i = cursor.m_i;
              runCount = cursor.m_n;
              left = cursor.m_left;
              runPtr = cursor.m_p;
              toListA = span->m_count;
              while (count > 0) {
                short marks = cell->m_count;
                int step;

                if (!(marks & WORLD_CELL_FLAG_VISITED)) {
                  if (toListA) {
                    *listA++ = cell;
                  } else {
                    *listB++ = cell;
                  }
                  cell->m_count = marks | WORLD_CELL_FLAG_VISITED;
                }
                if (skipLeft <= 0) {
                  if (left != 0 && run > 0) {
                    step = left = left - 1;
                  } else {
                    step = 0;
                    if (left == 0) {
                      i++;
                      runPtr++;
                      if (i >= runCount) {
                        step = -128;
                      }
                    }
                    if (step == 0) {
                      run = *runPtr;
                      if (run < 0) {
                        step = run;
                        if (i + 1 < runCount) {
                          runPtr++;
                          run = *runPtr;
                          i++;
                          left = run - 1;
                        } else {
                          left = 0xFF;
                        }
                      } else {
                        step = left = left - 1;
                      }
                    }
                  }
                  skipLeft = step - 1;
                } else {
                  step = skipLeft;
                  skipLeft--;
                  left--;
                }
                if (step < 0) {
                  count += step;
                  if (count <= 0) {
                    break;
                  }
                  cell++;
                  skipLeft = -1;
                } else {
                  cell++;
                  count--;
                }
              }
            }
          }
        }
      }
      xa -= slopeA;
      xb -= slopeB;
      span->m_z -= ONE;
      span->m_h += ONE;
    } while (span->m_h < 0);
    if (span->m_up) {
      int cellOffset = ONE - span->m_h;

      xa += slopeA - MULSHIFT(slopeA, cellOffset, 12);
      xb += slopeB - MULSHIFT(slopeB, cellOffset, 12);
    }
  }
  m_listA = listA;
  m_listB = listB;
  m_listC = listC;
  *pxa = xa;
  *pxb = xb;
  cursor.m_runs = 0;
}

/* The end of the frustum's file: its uninitialized global (docs/data_map.md,
 * ".bss"). The file is built with -fconserve-space (the Makefile), so it is a
 * common symbol, built by GCC's static initializer and destroyed by its
 * finalizer under its sentry (__sngFrustum, before it; gFrustum on 8). */
Frustum gFrustum;
