#include "langimg/plane.h"
#include "common.h"
#include "langimg/vecmath.h"
#include "langimg/vector.h"
#include "mulshift.h"
#include "psyq.h"

/* A vector from an angle, and the planes (was render_world.cpp's, the end of
 * chunk_66). */

extern "C" {
void VecFromAngle(short *a, Vector3 *v, int s);
}

/* A vector from an angle's sine and cosine, with s bits of fraction. */
void VecFromAngle(short *a, Vector3 *v, int s) {
  int t = 0;

  if (*a >= 0) {
    t = *(int *)rcossin_tbl[*a]; // the pair read as one word
  }
  v->vx = ((t >> 16) << 18) >> (30 - s);
  v->vy = 0;
  v->vz = (t << 18) >> (30 - s);
}

Plane *Plane::Init() {
  m_n = 0;
  m_d = 0;
  m_flip = 0;
  return this;
}

/* The plane through v with the normal n. */
void Plane::Set(Vector3 *n, Vector3 *v) {
  Vector3 *d = m_n;
  int x = n->vx;
  int y = n->vy;
  int z = n->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
  SetPoint(v);
}

/* The plane's distance set from a point on it. */
void Plane::SetPoint(Vector3 *v) {
  int x = MULSHIFT(m_n->vx, v->vx, 26);
  int y = MULSHIFT(m_n->vy, v->vy, 26);
  int z = MULSHIFT(m_n->vz, v->vz, 26);

  m_d = -(x + y + z);
  m_flip = 0;
}

/* A point's distance from a plane, on x and z only. */
int Plane::DistXZ(Vector3 *v) {
  int d;

  if (m_flip) {
    d = MULSHIFT(v->vx, -m_n->vx, 26);
    d += MULSHIFT(v->vz, -m_n->vz, 26);
  } else {
    d = MULSHIFT(v->vx, m_n->vx, 26);
    d += MULSHIFT(v->vz, m_n->vz, 26);
  }
  return d + m_d;
}

/* A point's distance from a plane. */
int Plane::Dist(Vector3 *v) {
  int vx = v->vx;
  int vy = v->vy;
  int vz = v->vz;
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
