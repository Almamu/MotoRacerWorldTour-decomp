#ifndef LANGIMG_VECMATH_H
#define LANGIMG_VECMATH_H

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/vector.h"
#include "psyq.h"

// The math library (chunks 67-68): 64-bit division and square roots,
// matrices (rotations, inverses, products through the GTE), quaternions,
// random numbers, and the vectors' operators. Angles are 4096 a turn, and
// "Fix" is 4.12 fixed point and "Shift" sh bits of fraction. A "To" function
// writes its first argument; the others work in place. No class is known, so
// the names are plain.

// A rotation (4.12): x, y, z, w
struct Quaternion {
  short x;
  short y;
  short z;
  short w;
};

extern "C" {
// The sines and cosines by angle (4.12; 4096 entries, a turn): [a][0] the sine,
// [a][1] the cosine (data, 0x800BF3A0)
extern short rcossin_tbl[][2];
// The tangents by angle (4096 entries; chunk_71b's data)
extern short gTanTable[];
// libgte's: v rotated by the GTE's rotation matrix into out, which it returns
// (PsyQ's VECTOR *, on the game's vectors)
Vector3 *ApplyRotMatrixLV(Vector3 *v, Vector3 *out);

// chunk_67
int MathDiv64(u32 lo, u32 hi, u32 d); // (lo, hi) / d
int MathShlDiv(int a, int s, int b);  // (a << s) / b
int MathSqrt(int x);
int MathSqrt64(u32 lo, u32 hi);
// Hand-written (src/langimg/helpers.s): a * b / c through a 64-bit product
int MulDiv64(int a, int b, int c);

Matrix *MatLookAt(Matrix *m, Vector3 *a, Vector3 *b); // from a to b, y up
void MatRotation(Matrix *m, int ax, int ay, int az);
void MatRotationV(Matrix *m, SVECTOR *r);
void MatTranspose(Matrix *d, Matrix *s);
void MatInvert(Matrix *m);
Matrix *MatInverse(Matrix *d, Matrix *s);
Matrix *MatLookAlong(Matrix *m, Matrix *s); // along s's third column, y up
Matrix *MatRotationY(Matrix *m, Matrix *s); // about y, from s's direction
SVECTOR *MatAngles(Matrix *m, SVECTOR *r);  // a rotation's angles, as Ry Rx Rz
SVECTOR *MatAnglesXYZ(Matrix *m,
                      SVECTOR *r);         // as Rx Ry Rz (through y's cosine)
Matrix *MatMulGte(Matrix *n, Matrix *out); // the GTE's rotation times n
Matrix *MatMul(Matrix *m, Matrix *n, Matrix *out);
Vector3 *VecRotate(Matrix *m, Vector3 *v,
                   Vector3 *out);                // v through m's rotation
Vector3 *VecRotateGte(Vector3 *v, Vector3 *out); // through the GTE's
Quaternion *QuatFromAxis(Quaternion *q, Vector3 *axis,
                         int a); // the rotation by a about axis (4.12)
void QuatRotate(Quaternion *q, Vector3 *o, Vector3 *v);
void QuatMatrix(Quaternion *q, Matrix *m);
int RandTimeSeed(void); // a seed: the time plus 0x12345678
void RandSeed(int i, int v);
int Rand(int i); // slot i's next number, 0 to 0x7FFF
void VecMin(Vector3 *a, Vector3 *b);
void VecMax(Vector3 *a, Vector3 *b);
void VecNormalize(Vector3 *v);        // to a length of 4096
void VecSetLength(Vector3 *v, int s); // to 1 << s

// chunk_68
void VecSetLength64(Vector3 *v, int sh); // VecSetLength through VecLength64
int VecLength(Vector3 *v);               // the square shifted to fit 32 bits
int VecLength64(Vector3 *v);
u32 VecLengthSq(Vector3 *v); // or 0xFFFFFFFF past 32 bits
u32 VecLengthSqShr(Vector3 *v, int n);
Vector3 *VecMulShift(Vector3 *v, int k, int sh);
Vector3 *VecMulFix32(Vector3 *v, int k); // the products in 32 bits
Vector3 *VecMulFix(Vector3 *v, int k);
Vector3 *VecMulToK(Vector3 *d, int k, Vector3 *s);
Vector3 *VecMulTo(Vector3 *d, Vector3 *s, int k);
Vector3 *VecDivTo(Vector3 *d, Vector3 *s, int k);
Vector3 *VecNegTo(Vector3 *d, Vector3 *s);
Vector3 *VecAddScalar(Vector3 *v, int k);
Vector3 *VecSubScalar(Vector3 *v, int k);
Vector3 *VecAddTo(Vector3 *d, Vector3 *a, Vector3 *b);
Vector3 *VecSubTo(Vector3 *d, Vector3 *a, Vector3 *b); // a - b
Vector3 *VecCrossFix(Vector3 *d, Vector3 *a, Vector3 *b);
Vector3 *VecCrossShift(Vector3 *d, Vector3 *a, Vector3 *b, int sh);
Vector3 *VecCrossShiftCall(Vector3 *d, Vector3 *a, Vector3 *b, int sh);
int VecDotFix(Vector3 *a, Vector3 *b);
int VecDotShift(Vector3 *a, Vector3 *b, int sh);
Vector3 *VecCross(Vector3 *d, Vector3 *a, Vector3 *b);
Vector3 *VecShlTo(Vector3 *d, Vector3 *s, int k);
Vector3 *VecShrTo(Vector3 *d, Vector3 *s, int k);
int VecEqual(Vector3 *a, Vector3 *b);
int VecNotEqual(Vector3 *a, Vector3 *b);
SVECTOR *SVecAdd(SVECTOR *v, SVECTOR *a);
SVECTOR *SVecAddTo(SVECTOR *d, SVECTOR *a, SVECTOR *b);
SVECTOR *SVecSubTo(SVECTOR *d, SVECTOR *a, SVECTOR *b);

// The "To" operators as void, for the callers that drop the result: a call
// through ((VecOp3 *)VecSubTo) leaves v0 out of the caller's registers, as
// the game's code was built (the pointer return moves them)
typedef void VecOp3(Vector3 *d, Vector3 *a, Vector3 *b);
typedef void VecOpK(Vector3 *d, Vector3 *s, int k);
typedef void VecOp1(Vector3 *d, Vector3 *s);
typedef void SVecOp3(SVECTOR *d, SVECTOR *a, SVECTOR *b);
typedef void MatOp2(MATRIX *d, MATRIX *s); // MatRotationY's

// d's position as shorts from s: an inline the game calls rather than inlines,
// its body in langimg/vecmath_late.h, which a file using it includes at its end
// (on Sony's SVECTOR, so not a member: as s's, its calls swap their registers)
inline void PosFromVec(SVECTOR *d, Vector3 *s);
}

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
  MatMul(a, b, this);
  VecRotateGte((Vector3 *)b->t, (Vector3 *)t);
  *(Vector3 *)t += *(Vector3 *)a->t;
}

inline void Matrix::Apply(Vector3 *v, Vector3 *out) {
  VecRotate(this, v, out);
  *out += *(Vector3 *)t;
}

inline void Matrix::Apply(Vector3 *v, Vector3 *tr, Vector3 *out) {
  VecRotate(this, v, out);
  *out += *tr;
}

#endif
