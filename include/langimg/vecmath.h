#ifndef LANGIMG_VECMATH_H
#define LANGIMG_VECMATH_H

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libgte.h>

// The math library (chunks 67-68): 64-bit division and square roots,
// matrices (rotations, inverses, products through the GTE), quaternions,
// random numbers, and the vectors' operators. Angles are 4096 a turn, and
// "Fix" is 4.12 fixed point and "Shift" sh bits of fraction. The operations
// on one object, and the vectors' operators, are members of Vector3, Matrix
// and Quaternion.

// A rotation (4.12): x, y, z, w
struct Quaternion {
  short x;
  short y;
  short z;
  short w;

  // the rotation by angle about axis
  Quaternion *FromAxis(Vector3 *axis, int angle);
  void Rotate(Vector3 *out, Vector3 *in);
  void ToMatrix(Matrix *out);
};

// The sines and cosines by angle (4.12; 4096 entries, a turn): [a][0] the sine,
// [a][1] the cosine (data, 0x800BF3A0)
extern short rcossin_tbl[][2];
// The table's cosine and sine of a (taken modulo a turn)
inline short TableCos(int angle) { return rcossin_tbl[angle & 0xFFF][1]; }
inline short TableSin(int angle) { return rcossin_tbl[angle & 0xFFF][0]; }
// The tangents by angle (4096 entries; chunk_71b's data)
extern short gTanTable[4096];
extern "C" {
// libgte's: v rotated by the GTE's rotation matrix into out, which it returns
// (PsyQ's VECTOR *, on the game's vectors)
Vector3 *ApplyRotMatrixLV(Vector3 *v, Vector3 *out);
}

// chunk_67
int MathDiv64(u32 low, u32 high, u32 divisor);     // (low, high) / divisor
int MathShlDiv(int value, int shift, int divisor); // (value << shift) / divisor
int MathSqrt(int value);
int MathSqrt64(u32 low, u32 high);
extern "C" {
// Hand-written (src/langimg/helpers.s): value * factor / divisor through a
// 64-bit product
int MulDiv64(int value, int factor, int divisor);
}

// The random numbers (random.cpp; the seeds are vecmath.cpp's): slots of seeds
// (gRandSeeds)
#define RANDOM_SEED_COUNT 9      // the slots (gRandSeeds)
#define RANDOM_MULTIPLIER 16807  // Park and Miller's
#define RANDOM_NUMBER_MAX 0x7FFF // Random::Next's largest

struct Random {
  static int TimeSeed(); // a seed: the time plus 0x12345678
  static void Seed(int slot, int seed);
  static int Next(int slot); // the slot's next number, 0 to RANDOM_NUMBER_MAX
};

// Matrix's members that call the math library
inline void Matrix::YawFrom(const Matrix &source) {
  int sinYaw = source.m[0][2];
  int cosYaw = source.m[2][2];
  // the length, then its inverse (ONE * ONE / length: 4.12)
  int length = MathSqrt(sinYaw * sinYaw + cosYaw * cosYaw);

  if (length) {
    length = ONE * ONE / length;
  }
  sinYaw = sinYaw * length >> 12;
  cosYaw = cosYaw * length >> 12;
  m[0][0] = cosYaw;
  m[1][0] = 0;
  m[2][0] = -sinYaw;
  m[0][1] = 0;
  m[1][1] = ONE;
  m[2][1] = 0;
  m[0][2] = sinYaw;
  m[1][2] = 0;
  m[2][2] = cosYaw;
  t[2] = 0;
  t[1] = 0;
  t[0] = 0;
}

inline void Matrix::Compose(Matrix *outer, Matrix *inner) {
  outer->Mul(inner, this);
  ((Vector3 *)inner->t)->RotateGte((Vector3 *)t);
  *(Vector3 *)t += *(Vector3 *)outer->t;
}

inline void Matrix::SetRotationY(int angle) {
  int cosine = rcossin_tbl[angle & 0xFFF][1];
  int sine = rcossin_tbl[angle & 0xFFF][0];

  m[1][1] = ONE;
  m[1][0] = 0;
  m[0][1] = 0;
  m[2][1] = 0;
  m[1][2] = 0;
  m[0][2] = sine;
  m[2][2] = cosine;
  m[0][0] = cosine;
  m[2][0] = -sine;
}

inline void Matrix::SetRotationZ(int angle) {
  int cosine = rcossin_tbl[angle & 0xFFF][1];
  int sine = rcossin_tbl[angle & 0xFFF][0];

  m[2][2] = ONE;
  m[2][0] = 0;
  m[0][2] = 0;
  m[2][1] = 0;
  m[1][2] = 0;
  m[1][1] = cosine;
  m[0][0] = cosine;
  m[0][1] = -sine;
  m[1][0] = sine;
}

// (the translation through Trans(), formed after the call: racecamera.cpp's eye
// block, D80b)
inline void Matrix::Apply(Vector3 *point, Vector3 *out) {
  this->Rotate(point, out);
  *out += *Trans();
}

inline void Matrix::Apply(Vector3 *point, Vector3 *trans, Vector3 *out) {
  this->Rotate(point, out);
  *out += *trans;
}

#endif
