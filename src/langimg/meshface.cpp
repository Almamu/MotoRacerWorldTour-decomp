#include "langimg/mesh.h"

/* A mesh's face made (MeshFace::Quad) and its four points set, after the
 * scene's layers (scenelayer.cpp) in the original object
 * (docs/matching/issue-62-langimg-chunk61.md). */

MeshFace MeshFace::Quad(int code, const MeshColour *col, u16 p0, u16 p1, u16 p2,
                        u16 p3) {
  return MeshFace(code, col, p0, p1, p2, p3);
}

void MeshFace::SetPoints(u16 p0, u16 p1, u16 p2, u16 p3) {
  m_points[0] = p0;
  m_points[1] = p1;
  m_points[2] = p2;
  m_points[3] = p3;
  m_flags |= LAST_POINT_QUAD;
}
