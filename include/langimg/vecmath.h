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

  Quaternion *FromAxis(Vector3 *axis, int a); // the rotation by a about axis
  void Rotate(Vector3 *o, Vector3 *v);
  void ToMatrix(Matrix *m);
};

// The sines and cosines by angle (4.12; 4096 entries, a turn): [a][0] the sine,
// [a][1] the cosine (data, 0x800BF3A0)
extern short rcossin_tbl[][2];
// The table's cosine and sine of a (taken modulo a turn)
inline short TableCos(int a) { return rcossin_tbl[a & 0xFFF][1]; }
inline short TableSin(int a) { return rcossin_tbl[a & 0xFFF][0]; }
// The tangents by angle (4096 entries; chunk_71b's data)
extern short gTanTable[4096];
extern "C" {
// libgte's: v rotated by the GTE's rotation matrix into out, which it returns
// (PsyQ's VECTOR *, on the game's vectors)
Vector3 *ApplyRotMatrixLV(Vector3 *v, Vector3 *out);
}

// chunk_67
int MathDiv64(u32 lo, u32 hi, u32 d); // (lo, hi) / d
int MathShlDiv(int a, int s, int b);  // (a << s) / b
int MathSqrt(int x);
int MathSqrt64(u32 lo, u32 hi);
extern "C" {
// Hand-written (src/langimg/helpers.s): a * b / c through a 64-bit product
int MulDiv64(int a, int b, int c);
}

// The random numbers (random.cpp; the seeds are vecmath.cpp's): slots of seeds
// (gRandSeeds)
struct Random {
  static int TimeSeed(); // a seed: the time plus 0x12345678
  static void Seed(int i, int v);
  static int Next(int i); // slot i's next number, 0 to 0x7FFF
};

// Matrix's members that call the math library
inline void Matrix::YawFrom(const Matrix &r) {
  int a = r.m[0][2];
  int b = r.m[2][2];
  int l = MathSqrt(a * a + b * b);

  if (l) {
    l = 0x1000000 / l;
  }
  a = a * l >> 12;
  b = b * l >> 12;
  m[0][0] = b;
  m[1][0] = 0;
  m[2][0] = -a;
  m[0][1] = 0;
  m[1][1] = 0x1000;
  m[2][1] = 0;
  m[0][2] = a;
  m[1][2] = 0;
  m[2][2] = b;
  t[2] = 0;
  t[1] = 0;
  t[0] = 0;
}

inline void Matrix::Compose(Matrix *a, Matrix *b) {
  a->Mul(b, this);
  ((Vector3 *)b->t)->RotateGte((Vector3 *)t);
  *(Vector3 *)t += *(Vector3 *)a->t;
}

inline void Matrix::SetRotationY(int a) {
  int cs = rcossin_tbl[a & 0xFFF][1];
  int sn = rcossin_tbl[a & 0xFFF][0];

  m[1][1] = 0x1000;
  m[1][0] = 0;
  m[0][1] = 0;
  m[2][1] = 0;
  m[1][2] = 0;
  m[0][2] = sn;
  m[2][2] = cs;
  m[0][0] = cs;
  m[2][0] = -sn;
}

inline void Matrix::SetRotationZ(int a) {
  int cs = rcossin_tbl[a & 0xFFF][1];
  int sn = rcossin_tbl[a & 0xFFF][0];

  m[2][2] = 0x1000;
  m[2][0] = 0;
  m[0][2] = 0;
  m[2][1] = 0;
  m[1][2] = 0;
  m[1][1] = cs;
  m[0][0] = cs;
  m[0][1] = -sn;
  m[1][0] = sn;
}

// (the translation through Trans(), formed after the call: racecamera.cpp's eye
// block, D80b)
inline void Matrix::Apply(Vector3 *v, Vector3 *out) {
  this->Rotate(v, out);
  *out += *Trans();
}

inline void Matrix::Apply(Vector3 *v, Vector3 *tr, Vector3 *out) {
  this->Rotate(v, out);
  *out += *tr;
}

#endif
