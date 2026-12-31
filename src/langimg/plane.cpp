#include "langimg/plane.h"
#include "common.h"
#include "langimg/collision.h"
#include "langimg/vecmath.h"
#include "langimg/vector.h"
#include "mulshift.h"

/* A vector from an angle, and the planes (was render_world.cpp's, the end of
 * chunk_66). */

/* A guest: CollEdge's (the collision classes are collision.cpp's, another
 * object), at the planes' head, where the original has it. */

/* A vector from an angle's sine and cosine, with fractionBits bits of
 * fraction. */
void CollEdge::Direction(Vector3 *dir, int fractionBits) const {
  int sinCos = 0;

  if (m_angle >= 0) {
    sinCos = *(int *)rcossin_tbl[m_angle]; // the pair read as one word
    // each half is 4.12; << 18 >> (30 - fractionBits) rescales it
  }
  dir->vx = ((sinCos >> 16) << 18) >> (30 - fractionBits);
  dir->vy = 0;
  dir->vz = (sinCos << 18) >> (30 - fractionBits);
}

Plane *Plane::Init() {
  m_n = 0;
  m_d = 0;
  m_flip = 0;
  return this;
}

/* The plane through point, with that normal. */
void Plane::Set(Vector3 *normal, Vector3 *point) {
  Vector3 *dest = m_n;
  int x = normal->vx;
  int y = normal->vy;
  int z = normal->vz;

  dest->vx = x;
  dest->vy = y;
  dest->vz = z;
  SetPoint(point);
}

/* The plane's distance set from a point on it. */
void Plane::SetPoint(Vector3 *point) {
  int x = MULSHIFT(m_n->vx, point->vx, 26);
  int y = MULSHIFT(m_n->vy, point->vy, 26);
  int z = MULSHIFT(m_n->vz, point->vz, 26);

  m_d = -(x + y + z);
  m_flip = 0;
}

/* A point's distance from a plane, on x and z only. */
int Plane::DistXZ(Vector3 *point) {
  int dist;

  if (m_flip) {
    dist = MULSHIFT(point->vx, -m_n->vx, 26);
    dist += MULSHIFT(point->vz, -m_n->vz, 26);
  } else {
    dist = MULSHIFT(point->vx, m_n->vx, 26);
    dist += MULSHIFT(point->vz, m_n->vz, 26);
  }
  return dist + m_d;
}

/* A point's distance from a plane. */
int Plane::Dist(Vector3 *point) {
  int vx = point->vx;
  int vy = point->vy;
  int vz = point->vz;
  int x = m_n->vx;
  int y = m_n->vy;
  int z = m_n->vz;

  if (m_flip) {
    x = -x;
    y = -y;
    z = -z;
  }
  return MULSHIFT(vx, x, 26) + MULSHIFT(vy, y, 26) + MULSHIFT(vz, z, 26) + m_d;
}
