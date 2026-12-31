#ifndef LANGIMG_MATRIX_H
#define LANGIMG_MATRIX_H

#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libgte.h>

// A rotation and translation: libgte's MATRIX (passed to libgte as one), with
// the game's small helpers as inline members. The math library's operations
// on it are in vecmath.h.
struct Matrix : MATRIX {
  // The translation as a vector
  Vector3 *Trans() { return (Vector3 *)t; }

  // The rotation's nine shorts as the words the GTE loads them in, two to a
  // word (the fifth word holds m[2][2] and the padding)
  const int *Words() const { return (const int *)m; }

  // The translation copied to d, its three words read first
  void GetTrans(Vector3 &d) {
    int x = t[0];
    int y = t[1];
    int z = t[2];

    d.vx = x;
    d.vy = y;
    d.vz = z;
  }

  // The translation set to v, its three fields read first
  void SetTrans(const Vector3 &v) {
    int x = v.vx;
    int y = v.vy;
    int z = v.vz;

    t[0] = x;
    t[1] = y;
    t[2] = z;
  }

  // The identity, each row from its diagonal out (the row's other two and
  // its translation in one chained assignment)
  void Identity() {
    m[0][0] = 0x1000;
    m[0][1] = m[0][2] = t[0] = 0;
    m[1][1] = 0x1000;
    m[1][0] = m[1][2] = t[1] = 0;
    m[2][2] = 0x1000;
    m[2][0] = m[2][1] = t[2] = 0;
  }

  // A copy of s, its eight words: three, two, then three at a time, each
  // word its own variable (one reused for two words gets other registers)
  void Copy(const Matrix &s) {
    const int *q = (const int *)&s;
    int *p = (int *)this;
    int x0 = q[0];
    int x1 = q[1];
    int x2 = q[2];
    int x3, x4, x5, x6, x7;

    p[0] = x0;
    p[1] = x1;
    p[2] = x2;
    x3 = q[3];
    x4 = q[4];
    p[3] = x3;
    p[4] = x4;
    x5 = q[5];
    x6 = q[6];
    x7 = q[7];
    p[5] = x5;
    p[6] = x6;
    p[7] = x7;
  }

  // A turn about y alone, from r's heading (its third column, flat) made
  // unit length; stored by columns, the translation cleared z first
  inline void YawFrom(const Matrix &r);
  // a times b, the translation b's turned by a plus a's
  inline void Compose(Matrix *a, Matrix *b);
  // A rotation from r's angles (Matrix::RotationXYZ's): an inline the game
  // calls, its body in vecmath_late.h, after its callers (a copy in each file)
  inline void Rotation(SVector *r);
  // v turned into out, plus the translation (or plus tr)
  inline void Apply(Vector3 *v, Vector3 *out);
  inline void Apply(Vector3 *v, Vector3 *tr, Vector3 *out);

  // The math library's operations (chunks 67-68)
  Matrix *LookAt(Vector3 *a, Vector3 *b);   // from a to b, y up
  void RotationXYZ(int ax, int ay, int az); // Rx Ry Rz from three angles
  void RotationYXZ(SVector *r);             // Ry Rx Rz from r's angles
  void Transpose(Matrix *s);                // s's transpose
  void Invert();
  Matrix *Inverse(Matrix *s);
  static Matrix LookAlong(Matrix *s); // along s's third column, y up
  SVector *AnglesYXZ(SVector *r);     // its angles, as Ry Rx Rz
  // A rotation about y from its direction (x and z of its third column;
  // vecmath.cpp)
  Matrix RotationY();
  SVector *AnglesXYZ(SVector *r); // as Rx Ry Rz (through y's cosine)
  Matrix *MulGte(Matrix *out);    // the GTE's rotation times this
  Matrix *Mul(Matrix *n, Matrix *out);
  Vector3 *Rotate(Vector3 *v, Vector3 *out); // v through its rotation
};

#endif
