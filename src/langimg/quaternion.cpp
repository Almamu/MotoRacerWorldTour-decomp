#include "common.h"
#include "langimg/vecmath.h"

/* The quaternions (Quaternion): from an axis and an angle, a vector turned,
 * the rotation matrix; GCC 2.91.66, -G1024, split addresses,
 * -fmove-all-movables -fwritable-strings, after the matrices' file
 * (matrix.cpp) (docs/source_files.md,
 * docs/matching/issue-68-langimg-chunk67.md). */

/* The rotation by a about axis v (4.12): v times the sine of half a, the
 * cosine of half a in w. */
Quaternion *Quaternion::FromAxis(Vector3 *v, int a) {
  int sn = rcossin_tbl[(a >> 1) & 0xFFF][0];

  this->x = v->vx * sn >> 12;
  this->y = v->vy * sn >> 12;
  this->z = v->vz * sn >> 12;
  this->w = rcossin_tbl[(a >> 1) & 0xFFF][1];
  return this;
}

/* Vector v turned by quaternion q into o (o's old value used for its dot
 * product with q's axis), in 4.12. */
void Quaternion::Rotate(Vector3 *o, Vector3 *v) {
  int s = (this->w * this->w - this->x * this->x - this->y * this->y -
           this->z * this->z)
              << 4 >>
          16;
  int d = (this->x * o->vx + this->y * o->vy + this->z * o->vz) << 4 >> 16;

  o->vx = (s * v->vx + 2 * (this->x * d) +
           (((this->w * this->y) >> 11) * v->vz -
            ((this->w * this->z) >> 11) * v->vy)) >>
          12;
  o->vy = (s * v->vy + 2 * (this->y * d) +
           (((this->w * this->z) >> 11) * v->vx -
            ((this->w * this->x) >> 11) * v->vz)) >>
          12;
  o->vz = (s * v->vz + 2 * (this->z * d) +
           (((this->w * this->x) >> 11) * v->vy -
            ((this->w * this->y) >> 11) * v->vx)) >>
          12;
}

/* A rotation matrix from a quaternion. */
void Quaternion::ToMatrix(Matrix *m) {
  int yy = this->y * this->y;
  int zz = this->z * this->z;
  int xy = this->x * this->y;
  int wz = this->w * this->z;
  int xz = this->x * this->z;
  int wy = this->w * this->y;
  int xx = this->x * this->x;
  int yz = this->y * this->z;
  int wx = this->w * this->x;

  m->m[0][0] = 0x1000 - ((yy + zz) >> 11);
  m->m[0][1] = (xy - wz) >> 11;
  m->m[0][2] = (xz + wy) >> 11;
  m->m[1][0] = (xy + wz) >> 11;
  m->m[1][1] = 0x1000 - ((xx + zz) >> 11);
  m->m[1][2] = (yz - wx) >> 11;
  m->m[2][0] = (xz - wy) >> 11;
  m->m[2][1] = (yz + wx) >> 11;
  m->m[2][2] = 0x1000 - ((xx + yy) >> 11);
  m->t[0] = 0;
  m->t[1] = 0;
  m->t[2] = 0;
}
