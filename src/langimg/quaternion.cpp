#include "common.h"
#include "langimg/vecmath.h"

/* The quaternions (Quaternion): from an axis and an angle, a vector turned,
 * the rotation matrix; GCC 2.91.66, -G1024, split addresses,
 * -fmove-all-movables -fwritable-strings, after the matrices' file
 * (matrix.cpp) (docs/source_files.md,
 * docs/matching/issue-68-langimg-chunk67.md). */

/* The rotation by angle about axis (4.12): axis times the sine of half the
 * angle, the cosine of half the angle in w. */
Quaternion *Quaternion::FromAxis(Vector3 *axis, int angle) {
  int halfSine = rcossin_tbl[(angle >> 1) & 0xFFF][0];

  this->x = axis->vx * halfSine >> 12;
  this->y = axis->vy * halfSine >> 12;
  this->z = axis->vz * halfSine >> 12;
  this->w = rcossin_tbl[(angle >> 1) & 0xFFF][1];
  return this;
}

/* Vector in turned by the quaternion into out (out's old value used for its dot
 * product with the axis), in 4.12. */
void Quaternion::Rotate(Vector3 *out, Vector3 *in) {
  int scale = (this->w * this->w - this->x * this->x - this->y * this->y -
               this->z * this->z)
                  << 4 >>
              16;
  int axisDot =
      (this->x * out->vx + this->y * out->vy + this->z * out->vz) << 4 >> 16;

  out->vx = (scale * in->vx + 2 * (this->x * axisDot) +
             (((this->w * this->y) >> 11) * in->vz -
              ((this->w * this->z) >> 11) * in->vy)) >>
            12;
  out->vy = (scale * in->vy + 2 * (this->y * axisDot) +
             (((this->w * this->z) >> 11) * in->vx -
              ((this->w * this->x) >> 11) * in->vz)) >>
            12;
  out->vz = (scale * in->vz + 2 * (this->z * axisDot) +
             (((this->w * this->x) >> 11) * in->vy -
              ((this->w * this->y) >> 11) * in->vx)) >>
            12;
}

/* A rotation matrix from a quaternion. */
void Quaternion::ToMatrix(Matrix *out) {
  int yy = this->y * this->y;
  int zz = this->z * this->z;
  int xy = this->x * this->y;
  int wz = this->w * this->z;
  int xz = this->x * this->z;
  int wy = this->w * this->y;
  int xx = this->x * this->x;
  int yz = this->y * this->z;
  int wx = this->w * this->x;

  out->m[0][0] = ONE - ((yy + zz) >> 11);
  out->m[0][1] = (xy - wz) >> 11;
  out->m[0][2] = (xz + wy) >> 11;
  out->m[1][0] = (xy + wz) >> 11;
  out->m[1][1] = ONE - ((xx + zz) >> 11);
  out->m[1][2] = (yz - wx) >> 11;
  out->m[2][0] = (xz - wy) >> 11;
  out->m[2][1] = (yz + wx) >> 11;
  out->m[2][2] = ONE - ((xx + yy) >> 11);
  out->t[0] = 0;
  out->t[1] = 0;
  out->t[2] = 0;
}
