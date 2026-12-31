#ifndef LANGIMG_MATRIX_H
#define LANGIMG_MATRIX_H

#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libgte.h>

struct CameraLens; // camera.h
struct CrashPoint; // crashbody.h

// A rotation and translation: libgte's MATRIX (passed to libgte as one), with
// the game's small helpers as inline members. The math library's operations
// on it are in vecmath.h.
struct Matrix : MATRIX {
  // The translation as a vector
  Vector3 *Trans() { return (Vector3 *)t; }
  const Vector3 *Trans() const { return (const Vector3 *)t; }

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
  void ClearTrans() {
    t[0] = 0;
    t[1] = 0;
    t[2] = 0;
  }
  // The same, each store through a pointer of its own (crashbody.cpp's)
  inline void ClearTransEach();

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

  // Its rotation from a's angles, the translation cleared
  void RotationNoTrans(SVector *a) {
    Rotation(a);
    t[2] = 0;
    t[1] = 0;
    t[0] = 0;
  }

  // racecamera.cpp's: a turn about y by y; this times half a turn about y
  // (r) into out, moved by tr; (0x3000, 0, 0) turned and moved by it
  inline void YawRotation(int y);
  inline void HalfTurn(long *tr, Matrix *out, Matrix *r);
  inline void ForwardPoint(Vector3 *out);
  // traffic.cpp's: this times r (through m, translation included) put back
  // in this, m's translation returned or given as mt
  inline long *PostMultiply(Matrix *r, Matrix *m);
  inline void PostMultiply(Matrix *r, Matrix *m, long *mt);

  // A turn about y alone, from r's heading (its third column, flat) made
  // unit length; stored by columns, the translation cleared z first
  inline void YawFrom(const Matrix &r);
  // a times b, the translation b's turned by a plus a's
  inline void Compose(Matrix *a, Matrix *b);
  // a times b, b's translation turned by a but not moved by a's
  void ComposeLinear(Matrix *a, Matrix *b) {
    a->Mul(b, this);
    ((Vector3 *)b->t)->RotateGte((Vector3 *)t);
  }
  // A rotation from r's angles (Matrix::RotationXYZ's): an inline the game
  // calls, its body in vecmath_late.h, after its callers (a copy in each file)
  inline void Rotation(SVector *r);
  // v turned into out, plus the translation (or plus tr)
  inline void Apply(Vector3 *v, Vector3 *out);
  inline void Apply(Vector3 *v, Vector3 *tr, Vector3 *out);
  // Turns about one axis, the rest the identity's: about x from the cosine
  // and sine, about y and z by an angle (y and z in vecmath.h; x
  // worldview_cam.cpp's)
  inline void SetRotationX(int c, int s);
  inline void SetRotationY(int a);
  inline void SetRotationZ(int a);
  // About y and z from the cosine and sine too (y traffic.cpp's, its
  // translation cleared)
  inline void SetRotationY(int c, int s);
  void SetRotationZ(int c, int s) {
    m[2][2] = 0x1000;
    m[2][0] = 0;
    m[0][2] = 0;
    m[2][1] = 0;
    m[1][2] = 0;
    m[1][1] = c;
    m[0][0] = c;
    m[0][1] = -s;
    m[1][0] = s;
  }
  // Its second row and translation scaled by l's m_yScale (camera.h)
  inline void ScaleRowY(CameraLens *l);
  // The camera's matrix (this) times m into s, m's translation through it
  // first (draw.cpp's)
  inline void ViewOf(Matrix *m, Matrix *s);
  // This times m, m's translation through it added to this one's
  // (shadow.cpp's)
  inline void ComposeWith(Matrix *m);
  // raceentry.cpp's (RaceEntry::Box): in turned into w and moved by the
  // translation, whose address goes to *tr after the turn, and w copied to
  // out; the model's frame; a corner added to the box
  inline void TurnAndMove(Vector3 **tr, Vector3 *in, Vector3 *w, Vector3 *out);
  inline void ModelFrame(Matrix *m, Matrix *r, Matrix *p, Vector3 *tr);
  inline void AddCorner(Vector3 *c, Vector3 *v, Vector3 *lo, Vector3 *hi);
  // (0, 0, -0x1000) turned by e's angles into d, the translation cleared
  // (racestep.cpp's)
  inline void ForwardOf(SVector *e, Vector3 *d);
  // Mul and Rotate through inlines of their own, their arguments copied
  // (Frustum's and MotoBase::PlaceColl's registers)
  inline void MulInto(Matrix *n, Matrix *out);
  inline void RotateInto(Vector3 *v, Vector3 *out);
  // The translation set to x, and v's y and z (canimmove.cpp's)
  inline void SetTransWithX(int x, Vector3 *v);
  // Its z column into v (bike.cpp's)
  inline void GetColumnZ(Vector3 *v);
  // This times right into out through a local, the translation included
  // (cobjet.cpp's)
  inline void ComposeTo(Matrix *right, Matrix *out);
  // crashbody.cpp's pivots: c (or p[0]'s placed point) turned and moved,
  // into rc, c - rc into dv, then the translation set to d (cleared first,
  // or already); the translation's address returned
  inline Vector3 *PivotAbout(Vector3 *c, Vector3 *d, Vector3 *rc, Vector3 *dv);
  inline Vector3 *PivotStart(CrashPoint **p, Vector3 *d, Vector3 *rc,
                             Vector3 *dv);
  // The GTE's rotation and translation set to the light matrix times this
  // (anim.cpp's drawing)
  inline void SetLightRotation() const;
  inline void SetLightTranslation();

  // The math library's operations (chunks 67-68)
  Matrix *LookAt(Vector3 *a, Vector3 *b);   // from a to b, y up
  void RotationXYZ(int ax, int ay, int az); // Rx Ry Rz from three angles
  inline void RotationXYZ(SVector *r);      // from r's (crashbody.cpp's)
  void RotationYXZ(SVector *r);             // Ry Rx Rz from r's angles
  void Transpose(Matrix *s);                // s's transpose
  void Invert();
  Matrix *Inverse(Matrix *s);
  static Matrix LookAlong(Matrix *s); // along s's third column, y up
  SVector *AnglesYXZ(SVector *r);     // its angles, as Ry Rx Rz
  // A rotation about y from its direction (x and z of its third column;
  // matrix.cpp)
  Matrix RotationY();
  SVector *AnglesXYZ(SVector *r); // as Rx Ry Rz (through y's cosine)
  Matrix *MulGte(Matrix *out);    // the GTE's rotation times this
  Matrix *Mul(Matrix *n, Matrix *out);
  Vector3 *Rotate(Vector3 *v, Vector3 *out); // v through its rotation
};

#endif
