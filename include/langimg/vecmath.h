#ifndef LANGIMG_VECMATH_H
#define LANGIMG_VECMATH_H

#include "common.h"
#include "langimg/matrix.h"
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
// A vector on x and z from a collision face's edge's angle (an index of
// rcossin_tbl; negative: none, the zero vector), with s bits of fraction
// (plane.cpp)
struct CollEdge; // collision.h
void VecFromAngle(const CollEdge *e, Vector3 *v, int s);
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

// The random numbers (vecmath.cpp): slots of seeds (gRandSeeds)
struct Random {
  static int TimeSeed(); // a seed: the time plus 0x12345678
  static void Seed(int i, int v);
  static int Next(int i); // slot i's next number, 0 to 0x7FFF
};

// chunk_68
SVECTOR *SVecAdd(SVECTOR *v, SVECTOR *a);

// d's position as shorts from s: an inline the game calls rather than inlines,
// its body in langimg/vecmath_late.h, which a file using it includes at its end
// (on Sony's SVECTOR, so not a member: as s's, its calls swap their registers)
inline void PosFromVec(SVECTOR *d, Vector3 *s);

// Sony's SVECTOR's sum and difference (chunk_68), returned by value
SVECTOR operator+(const SVECTOR &a, const SVECTOR &b);
SVECTOR operator-(const SVECTOR &a, const SVECTOR &b);

// The small vector and matrix helpers the original's files inline (one copy
// per file in the binary, written by GCC)

// s's words as shorts in d, all three read first (PosFromVec's code, inlined)
inline void SVecFromVec(SVECTOR *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// s's shorts as words in d, all three read first
inline void VecFromSVec(Vector3 *d, SVECTOR *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// v set to (x, y, z)
inline void SVecSet(SVECTOR *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

// v zeroed, x first
inline void SVecZero(SVECTOR *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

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

inline void Matrix::Apply(Vector3 *v, Vector3 *out) {
  this->Rotate(v, out);
  *out += *(Vector3 *)t;
}

inline void Matrix::Apply(Vector3 *v, Vector3 *tr, Vector3 *out) {
  this->Rotate(v, out);
  *out += *tr;
}

#endif
