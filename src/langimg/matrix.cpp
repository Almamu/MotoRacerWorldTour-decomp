#include "langimg/matrix.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <inline_c.h>

// The GTE macros' register numbers (inline_c.h: mtc2/mfc2/ctc2 $n) are pasted
// into the instructions' text, so they stay numbers: 8 IR0, 9-11 IR1-3, 0-1
// V0, 25-27 MAC1-3, and control registers 0-4 the rotation matrix.

/* The math's helpers (64-bit divisions and square roots) and the matrices
 * (Matrix): looks, rotations, transposes, inverses, angles and products, and
 * a vector through the GTE's rotation (Vector3::RotateGte, the matrices'
 * inline); GCC 2.91.66, -G1024, split addresses, -fmove-all-movables
 * -fwritable-strings, after the script's file (script.cpp)
 * (docs/source_files.md, docs/matching/issue-68-langimg-chunk67.md). */

extern u16 gAcosTable[]; // an arc cosine table

/* A 64-bit value (low, high) divided by a 32-bit one, 16 bits at a time: the
 * divisor rounded up to its top half for the estimates, the estimate's
 * product taken off in 64 bits. */
int MathDiv64(u32 low, u32 high, u32 divisor) {
  int steps = 2;
  u32 divisorTop = (divisor >> 16) + ((divisor & 0xFFFF) != 0);
  u32 quotient = 0;

  while (!(high >> 16) && steps) {
    high = (high << 16) | (low >> 16);
    low <<= 16;
    steps--;
  }
  while (steps || high >= divisor) {
    if (high >= divisor) {
      u32 digit;

      DIVU(high, divisor);
      MFLO(digit);
      quotient += digit;
      MFHI(high);
      if (steps) {
        if (!(high >> 16)) {
          high = (high << 16) | (low >> 16);
          low <<= 16;
          steps--;
        }
        quotient <<= 16;
      }
    } else {
      u32 estimate;
      u32 productLow, productHigh;
      int shifted;

      DIVU(high, divisorTop);
      MFLO(estimate);
      MULTU(estimate << 16, divisor);
      quotient += estimate;
      MFLO(productLow);
      MFHI(productHigh);
      high -= productHigh;
      high -= low < productLow;
      low -= productLow;
      shifted = 0;
      if (!(high >> 16) && steps) {
        high = (high << 16) | (low >> 16);
        low <<= 16;
        steps--;
        shifted = 1;
      }
      if (shifted && steps && high < divisor) {
        quotient <<= 16;
      }
    }
  }
  return quotient;
}

/* (value << shift) / divisor through a 64-bit division. The magnitude is
 * shifted in place after the high word is taken: the high word is computed
 * first and the low one goes straight into the argument register. */
int MathShlDiv(int value, int shift, int divisor) {
  int divisorSign = divisor >> 31;
  int valueSign;
  int result;

  if (divisorSign) {
    divisor = -divisor;
  }
  valueSign = value >> 31;
  if (valueSign) {
    value = -value;
  }
  {
    u32 high = (u32)value >> (32 - shift);

    value <<= shift;
    result = MathDiv64(value, high, divisor);
  }
  if (valueSign != divisorSign) {
    result = -result;
  }
  return result;
}

/* A square root, rounded, by pairs of bits from the GTE's leading zeros. */
int MathSqrt(int value) {
  u32 bits;
  u32 root;
  u32 remainder;
  int pairs;

  if ((u32)value < 2) {
    return value;
  }
  bits = value;
  root = 0;
  remainder = 0;
  pairs = 15;
  if (value >= 0) {
    int zeros;
    GTE_LZC(zeros, value);
    zeros /= 2;
    pairs -= zeros;
    bits = value << (zeros * 2);
  }
  do {
    u32 trial;
    remainder = (remainder << 2) | (bits >> 30);
    root <<= 1;
    trial = (root << 1) + 1;
    bits <<= 2;
    if (remainder >= trial) {
      root++;
      remainder -= trial;
    }
  } while (--pairs != -1);
  if (value - root * root >= root - 1) {
    root++;
  }
  return root;
}

/* A 64-bit value's square root (low, high), rounded, two bits a pass from the
 * GTE's leading zeros: 30 passes on a 32-bit remainder, then two on 64. */
int MathSqrt64(u32 low, u32 high) {
  u32 bitsLow;
  u32 bitsHigh;
  u32 remainderHigh;
  u32 remainderLow;
  u32 root;
  int pairs;

  if (low < 2 && !high) {
    return low;
  }
  bitsLow = low;
  bitsHigh = high;
  remainderHigh = 0;
  remainderLow = 0;
  root = 0;
  pairs = 29;
  if ((int)bitsHigh >= 0) {
    int zeros;

    GTE_LZC(zeros, bitsHigh);
    zeros /= 2;
    pairs -= zeros;
    bitsHigh = (bitsHigh << (zeros * 2)) | (bitsLow >> (32 - zeros * 2));
    bitsLow <<= zeros * 2;
  }
  do {
    u32 trial;

    remainderLow = (remainderLow << 2) | (bitsHigh >> 30);
    bitsHigh = (bitsHigh << 2) | (bitsLow >> 30);
    root <<= 1;
    trial = (root << 1) + 1;
    bitsLow <<= 2;
    if (remainderLow >= trial) {
      root++;
      remainderLow -= trial;
    }
  } while (--pairs != -1);
  pairs = 1;
  do {
    u32 trialLow, trialHigh, doubled;

    remainderHigh = (remainderHigh << 2) | (remainderLow >> 30);
    remainderLow = (remainderLow << 2) | (bitsHigh >> 30);
    root <<= 1;
    doubled = root << 1;
    trialHigh = doubled < root;
    trialLow = doubled + 1;
    trialHigh += trialLow < doubled;
    bitsHigh <<= 2;
    if (remainderHigh != trialHigh ? remainderHigh >= trialHigh
                                   : remainderLow >= trialLow) {
      root++;
      remainderHigh -= trialHigh;
      remainderHigh -= remainderLow < trialLow;
      remainderLow -= trialLow;
    }
  } while (--pairs != -1);
  if (root != (u32)-1) {
    u32 rootLess = root - 1;

    SQRU64(bitsLow, bitsHigh, root);
    bitsHigh = high - bitsHigh;
    bitsHigh -= low < bitsLow;
    bitsLow = low - bitsLow;
    if (bitsHigh || bitsLow >= rootLess) {
      root++;
    }
  }
  return root;
}

/* A matrix looking from eye to target, y up. */
Matrix *Matrix::LookAt(Vector3 *eye, Vector3 *target) {
  Vector3 z;
  Vector3 x;
  Vector3 y;

  z.Set(*target - *eye);
  z.Normalize();
  x.Set(Vector3::Make(0, ONE, 0).Cross(z));
  x.Normalize();
  y.Set(z.Cross(x));
  y.Normalize();
  this->t[2] = 0;
  this->t[1] = 0;
  this->t[0] = 0;
  this->m[0][0] = x.vx;
  this->m[1][0] = x.vy;
  this->m[2][0] = x.vz;
  this->m[0][1] = y.vx;
  this->m[1][1] = y.vy;
  this->m[2][1] = y.vz;
  this->m[0][2] = z.vx;
  this->m[1][2] = z.vy;
  this->m[2][2] = z.vz;
  return this;
}

/* The rotation matrix from three angles (4096 a turn), its products of sines
 * and cosines through the GTE's gpf and op and the multiplier. */
void Matrix::RotationXYZ(int angleX, int angleY, int angleZ) {
  int ir1;
  int ir2;
  short (*table)[2] = rcossin_tbl;
  short *entry;
  int sx, cx, sy, cy, sz, cz;
  int product, ir3;
  u32 multiplied;

  entry = table[angleX & 0xFFF];
  cx = entry[1];
  sx = entry[0];
  entry = table[angleY & 0xFFF];
  cy = entry[1];
  sy = entry[0];
  entry = table[angleZ & 0xFFF];
  cz = entry[1];
  sz = entry[0];
  MULT(sx, sy);
  GTE_MTC2(cy, 8);
  GTE_MTC2(cz, 9);
  GTE_MTC2(-sz, 10);
  GTE_MTC2(-sx, 11);
  gte_gpf12();
  this->m[0][2] = sy;
  GTE_MFC2(ir1, 9);
  GTE_MFC2(ir2, 10);
  GTE_MFC2(ir3, 11);
  MFLO(multiplied);
  product = multiplied >> 12;
  GTE_MTC2(cx, 9);
  MULT(cx, sy);
  GTE_MTC2(-product, 10);
  GTE_MTC2(sz, 11);
  GTE_CTC2(product, 0);
  GTE_CTC2(cx, 2);
  GTE_CTC2(cz, 4);
  gte_op12();
  this->m[0][0] = ir1;
  this->m[0][1] = ir2;
  this->m[1][2] = ir3;
  GTE_MFC2(ir1, 9);
  GTE_MFC2(ir2, 10);
  MFLO(multiplied);
  product = multiplied >> 12;
  GTE_MTC2(sx, 9);
  MULT(cx, cy);
  GTE_MTC2(product, 10);
  GTE_MTC2(sz, 11);
  GTE_CTC2(-product, 0);
  GTE_CTC2(sx, 2);
  gte_op12();
  this->m[1][0] = ir1;
  this->m[1][1] = ir2;
  GTE_MFC2(ir1, 9);
  GTE_MFC2(ir2, 10);
  this->m[2][0] = ir1;
  this->m[2][1] = ir2;
  MFLO(multiplied);
  this->m[2][2] = multiplied >> 12;
}

/* The rotation matrix from a vector of three angles, the products in the
 * other order of axes from Matrix::RotationXYZ's. */
void Matrix::RotationYXZ(SVector *angles) {
  int ir1;
  int ir2;
  short (*table)[2] = rcossin_tbl;
  short *entry;
  int sx, cx, sy, cy, sz, cz;
  int angle, angleY;
  int product, ir3;
  u32 multiplied;

  angle = angles->vx;
  angleY = angles->vy;
  entry = table[angle & 0xFFF];
  cx = entry[1];
  sx = entry[0];
  entry = table[angleY & 0xFFF];
  cy = entry[1];
  sy = entry[0];
  angle = angles->vz;
  entry = table[angle & 0xFFF];
  cz = entry[1];
  sz = entry[0];
  MULT(sx, sy);
  GTE_MTC2(cx, 8);
  GTE_MTC2(sy, 9);
  GTE_MTC2(sz, 10);
  GTE_MTC2(cz, 11);
  gte_gpf12();
  this->m[1][2] = -sx;
  GTE_MFC2(ir1, 9);
  GTE_MFC2(ir2, 10);
  GTE_MFC2(ir3, 11);
  MFLO(multiplied);
  product = multiplied >> 12;
  GTE_MTC2(cz, 9);
  MULT(cy, sx);
  GTE_MTC2(-sz, 10);
  GTE_MTC2(cy, 11);
  GTE_CTC2(sz, 0);
  GTE_CTC2(cz, 2);
  GTE_CTC2(product, 4);
  gte_op12();
  this->m[0][2] = ir1;
  this->m[1][0] = ir2;
  this->m[1][1] = ir3;
  GTE_MFC2(ir1, 9);
  GTE_MFC2(ir2, 10);
  MFLO(multiplied);
  product = multiplied >> 12;
  GTE_MTC2(product, 9);
  MULT(cx, cy);
  GTE_MTC2(sy, 10);
  GTE_MTC2(sz, 11);
  GTE_CTC2(-sy, 0);
  GTE_CTC2(product, 2);
  GTE_CTC2(cz, 4);
  gte_op12();
  this->m[0][0] = ir1;
  this->m[0][1] = ir2;
  GTE_MFC2(ir1, 9);
  GTE_MFC2(ir2, 10);
  this->m[2][0] = ir1;
  this->m[2][1] = ir2;
  MFLO(multiplied);
  this->m[2][2] = multiplied >> 12;
}

/* This = source's transpose, its translation copied. */
void Matrix::Transpose(Matrix *source) {
  short first;
  short second;
  short third;
  int x;
  int y;
  int z;

  first = source->m[0][0];
  second = source->m[1][0];
  third = source->m[2][0];
  this->m[0][0] = first;
  this->m[0][1] = second;
  this->m[0][2] = third;
  first = source->m[0][1];
  second = source->m[1][1];
  third = source->m[2][1];
  this->m[1][0] = first;
  this->m[1][1] = second;
  this->m[1][2] = third;
  first = source->m[0][2];
  second = source->m[1][2];
  third = source->m[2][2];
  this->m[2][0] = first;
  this->m[2][1] = second;
  this->m[2][2] = third;
  x = source->t[0];
  y = source->t[1];
  z = source->t[2];
  this->t[0] = x;
  this->t[1] = y;
  this->t[2] = z;
}

/* The matrix inverted in place: transposed, its translation through it and
 * negated. */
void Matrix::Invert() {
  Vector3 trans;
  short swap;

  swap = this->m[0][1];
  this->m[0][1] = this->m[1][0];
  this->m[1][0] = swap;
  swap = this->m[0][2];
  this->m[0][2] = this->m[2][0];
  this->m[2][0] = swap;
  swap = this->m[1][2];
  this->m[1][2] = this->m[2][1];
  this->m[2][1] = swap;
  this->Rotate((Vector3 *)this->t, &trans);
  {
    int x = trans.vx;
    int y = trans.vy;
    int z = trans.vz;

    x = -x;
    y = -y;
    z = -z;
    this->t[0] = x;
    this->t[1] = y;
    this->t[2] = z;
  }
}

/* This = source inverted. */
Matrix *Matrix::Inverse(Matrix *source) {
  Vector3 *trans = (Vector3 *)this->t;
  short first;
  short second;
  short third;

  first = source->m[0][0];
  second = source->m[1][0];
  third = source->m[2][0];
  this->m[0][0] = first;
  this->m[0][1] = second;
  this->m[0][2] = third;
  first = source->m[0][1];
  second = source->m[1][1];
  third = source->m[2][1];
  this->m[1][0] = first;
  this->m[1][1] = second;
  this->m[1][2] = third;
  first = source->m[0][2];
  second = source->m[1][2];
  third = source->m[2][2];
  this->m[2][0] = first;
  this->m[2][1] = second;
  this->m[2][2] = third;
  this->Rotate((Vector3 *)source->t, trans);
  trans->Negate();
  return this;
}

/* A matrix looking along source's third column, y up (by value: its hidden
 * pointer is where a member's this would be). */
Matrix Matrix::LookAlong(Matrix *source) return result {
  Vector3 up;
  Vector3 forward;

  up.Set(0, ONE, 0);
  forward.vx = source->m[2][0];
  forward.vy = source->m[2][1];
  forward.vz = source->m[2][2];
  Vector3 side = up.Cross(forward);
  side.Normalize();
  up.Set(forward.Cross(side) >> 12);
  result.t[2] = 0;
  result.t[1] = 0;
  result.t[0] = 0;
  result.m[0][0] = side.vx;
  result.m[1][0] = side.vy;
  result.m[2][0] = side.vz;
  result.m[0][1] = up.vx;
  result.m[1][1] = up.vy;
  result.m[2][1] = up.vz;
  result.m[0][2] = forward.vx;
  result.m[1][2] = forward.vy;
  result.m[2][2] = forward.vz;
}

/* A rotation about y from the matrix's direction (x and z of its third column),
 * its length approximated. */
Matrix Matrix::RotationY() return result {
  int x = this->m[0][2];
  int z = this->m[2][2];
  int absX = x < 0 ? -x : x;
  int absZ = z < 0 ? -z : z;
  int scale = absZ;

  if (absZ < absX) {
    scale = absX;
  }
  scale = ONE * ONE / ((absX + absZ + scale * 2) / 3);
  result.m[1][0] = 0;
  result.m[0][1] = 0;
  result.m[2][1] = 0;
  result.m[1][2] = 0;
  result.t[2] = 0;
  result.t[1] = 0;
  result.t[0] = 0;
  result.m[1][1] = ONE;
  x = x * scale >> 12;
  result.m[2][0] = -x;
  result.m[0][2] = x;
  z = z * scale >> 12;
  result.m[0][0] = z;
  result.m[2][2] = z;
}

/* The angles of a rotation matrix. */
SVector *Matrix::AnglesYXZ(SVector *angles) {
  angles->vx = DEGREES(90) - gAcosTable[(ONE - this->m[1][2]) >> 1];
  angles->vy = ratan2(this->m[0][2], this->m[2][2]);
  angles->vz = ratan2(this->m[1][0], this->m[1][1]);
  return angles;
}

/* The angles of a rotation matrix, as Rx Ry Rz (Matrix::AnglesYXZ' are Ry Rx
 * Rz): y from m[0][2] (its sine), x and z through its cosine. */
SVector *Matrix::AnglesXYZ(SVector *angles) {
  int sinY = this->m[0][2];
  int cosY = MathSqrt(ONE * ONE - sinY * sinY);
  int sinZ;
  int cosZ;

  if (cosY > 0) {
    int cosX;

    angles->vy = ratan2(sinY, cosY);
    cosX = (this->m[2][2] << 12) / cosY;
    angles->vx = ratan2(-(this->m[1][2] << 12) / cosY, cosX);
    cosZ = (this->m[0][0] << 12) / cosY;
    sinZ = -(this->m[0][1] << 12) / cosY;
  } else {
    angles->vy = sinY >= 0 ? DEGREES(90) : -DEGREES(90);
    angles->vx = 0;
    cosZ = this->m[1][1];
    sinZ = this->m[1][0];
  }
  angles->vz = ratan2(sinZ, cosZ);
  return angles;
}

/* The GTE's rotation matrix times this, into out: its columns through IR, V0
 * and V1 in turn, the products' columns packed back into rows. Returns out. */
Matrix *Matrix::MulGte(Matrix *out) {
  int *source = (int *)this;
  int *dest = (int *)out;
  int x, y, z, u, p, q;

  x = source[0];
  y = source[1];
  z = source[3];
  GTE_MTC2(x, 9);
  GTE_MTC2(y >> 16, 10);
  GTE_MTC2(z, 11);
  x = (u32)x >> 16;
  z = (u32)z >> 16;
  GTE_MVMVA_B(1, 0, 3, 3, 0);
  u = source[2];
  GTE_MTC2(z, 1);
  x |= u << 16;
  GTE_MTC2(x, 0);
  GTE_MFC2(x, 9);
  GTE_MFC2(z, 10);
  GTE_MFC2(p, 11);
  GTE_MVMVA_B(1, 0, 0, 3, 0);
  u = (y & 0xFFFF) | (u & 0xFFFF0000);
  GTE_MTC2(u, 2);
  GTE_LWC2(3, 16, source);
  GTE_MFC2(y, 9);
  GTE_MFC2(u, 10);
  GTE_MFC2(q, 11);
  GTE_MVMVA_B(1, 0, 1, 3, 0);
  dest[0] = (x & 0xFFFF) | (y << 16);
  dest[3] = (p & 0xFFFF) | (q << 16);
  GTE_MFC2(x, 9);
  GTE_MFC2(y, 10);
  dest[1] = (x & 0xFFFF) | (z << 16);
  dest[2] = (u & 0xFFFF) | (y << 16);
  GTE_SWC2(11, 16, dest);
  return out;
}

/* This times other (this set as the GTE's rotation matrix): MulGte's steps,
 * written out. The matrix goes through $v1 and $a2 (GTE_SET_ROT_R picked $a3);
 * through an inline of MulGte's code, two of other's words swap $t0 and $t1. */
Matrix *Matrix::Mul(Matrix *other, Matrix *out) {
  int *source = (int *)other;
  int *dest = (int *)out;
  int *destCopy;
  int x, y, z, u, p, q;

  GTE_SET_ROT_VA2(this);
  x = source[0];
  y = source[1];
  z = source[3];
  GTE_MTC2(x, 9);
  GTE_MTC2(y >> 16, 10);
  GTE_MTC2(z, 11);
  x = (u32)x >> 16;
  z = (u32)z >> 16;
  GTE_MVMVA_B(1, 0, 3, 3, 0);
  u = source[2];
  GTE_MTC2(z, 1);
  x |= u << 16;
  GTE_MTC2(x, 0);
  GTE_MFC2(x, 9);
  GTE_MFC2(z, 10);
  GTE_MFC2(p, 11);
  GTE_MVMVA_B(1, 0, 0, 3, 0);
  u = (y & 0xFFFF) | (u & 0xFFFF0000);
  GTE_MTC2(u, 2);
  GTE_LWC2(3, 16, source);
  GTE_MFC2(y, 9);
  GTE_MFC2(u, 10);
  GTE_MFC2(q, 11);
  GTE_MVMVA_B(1, 0, 1, 3, 0);
  dest[0] = (x & 0xFFFF) | (y << 16);
  dest[3] = (p & 0xFFFF) | (q << 16);
  destCopy = dest;
  GTE_MFC2(x, 9);
  GTE_MFC2(y, 10);
  dest[1] = (x & 0xFFFF) | (z << 16);
  dest[2] = (u & 0xFFFF) | (y << 16);
  GTE_SWC2(11, 16, destCopy);
  return out;
}

/* A vector through the rotation matrix at full precision: each component's
 * top bits (x >> 15, the sign kept apart) through IR unshifted, its low 15
 * bits through V0, then the two added. Returns out. */
inline Vector3 *Vector3::RotateGteInline(Vector3 *out) {
  int x = vx;
  int y = vy;
  int z = vz;
  int highX, highY, highZ;

  if (x < 0) {
    x = -x;
    highX = -(x >> 15);
    x = -(x & 0x7FFF);
  } else {
    highX = x >> 15;
    x &= 0x7FFF;
  }
  if (y < 0) {
    y = -y;
    highY = -(y >> 15);
    y = -(y & 0x7FFF);
  } else {
    highY = y >> 15;
    y &= 0x7FFF;
  }
  if (z < 0) {
    z = -z;
    highZ = -(z >> 15);
    z = -(z & 0x7FFF);
  } else {
    highZ = z >> 15;
    z &= 0x7FFF;
  }
  GTE_MTC2(highX, 9);
  GTE_MTC2(highY, 10);
  GTE_MTC2(highZ, 11);
  GTE_MVMVA(0, 0, 3, 3, 0);
  GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
  GTE_MTC2(z, 1);
  GTE_MFC2(highX, 25);
  GTE_MFC2(highY, 26);
  GTE_MFC2(highZ, 27);
  GTE_MVMVA_B(1, 0, 0, 3, 0);
  highX <<= 3;
  highY <<= 3;
  highZ <<= 3;
  GTE_MFC2(x, 25);
  GTE_MFC2(y, 26);
  GTE_MFC2(z, 27);
  x += highX;
  y += highY;
  z += highZ;
  out->vx = x;
  out->vy = y;
  out->vz = z;
  return out;
}

/* point through the matrix's rotation (the GTE's rotation matrix set from it).
 */
Vector3 *Matrix::Rotate(Vector3 *point, Vector3 *out) {
  GTE_SET_ROT_R(this);
  return point->RotateGteInline(out);
}

/* The vector through the GTE's rotation matrix. */
Vector3 *Vector3::RotateGte(Vector3 *out) { return RotateGteInline(out); }
