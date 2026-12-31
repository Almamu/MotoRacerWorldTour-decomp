#ifndef LANGIMG_VECTOR_H
#define LANGIMG_VECTOR_H

#include "common.h"
#include <libgte.h>

// A position or a direction: three words (libgte's VECTOR without the pad).
// Its small helpers are inline members; the math library's operations
// (vecmath.h) are functions on it.
struct Vector3 {
  long vx, vy, vz;

  // Set to (x, y, z)
  void Set(int x, int y, int z) {
    vx = x;
    vy = y;
    vz = z;
  }
  // (x, y, z) as a new vector: a temporary built in place (a constructor
  // would give the classes holding vectors constructors of their own)
  static inline Vector3 Make(int x, int y, int z);
  // Set, returning it (traffic.cpp's cross products with the up vector)
  Vector3 *SetTo(int x, int y, int z) {
    vx = x;
    vy = y;
    vz = z;
    return this;
  }
  // A copy of s, its three fields read first
  void Set(const Vector3 &s) {
    int x = s.vx;
    int y = s.vy;
    int z = s.vz;

    vx = x;
    vy = y;
    vz = z;
  }
  // A copy of s, field by field (each read just before its store)
  void Copy(const Vector3 &s) {
    vx = s.vx;
    vy = s.vy;
    vz = s.vz;
  }
  // The three fields set to k in one chained assignment (z stored first)
  void SetAll(int k) { vx = vy = vz = k; }
  // Negated in place, all three loads first
  void Negate() {
    int x = vx;
    int y = vy;
    int z = vz;

    vx = -x;
    vy = -y;
    vz = -z;
  }
  // Zeroed, x first
  void Zero() {
    vx = 0;
    vy = 0;
    vz = 0;
  }

  // The math library's in-place operations (chunk_68), each returning *this
  Vector3 &operator*=(int k);
  Vector3 &operator/=(int k);
  Vector3 &operator+=(const Vector3 &a);
  // += through an inline of its own (MotoBase::PlaceColl's registers)
  inline void Add(const Vector3 *t);
  // x, and src's y and z (canimmove.cpp's and particle.cpp's)
  void SetWithX(int x, Vector3 *src) {
    int y = src->vy;
    int z = src->vz;

    vx = x;
    vy = y;
    vz = z;
  }
  // A falling body's step, this times 0xCC >> 12 through *pb (crashbody.cpp's)
  inline Vector3 FallDelta(Vector3 **pb);
  // particle.cpp's: each field a random spread of range about 0; src copied,
  // its x pinned to $v1 (Particles::Emit's registers)
  inline void SetRandomSpread(short range);
  inline void CopyPinned(Vector3 *src);
  inline void SetSumOf(Vector3 *first, Vector3 *second); // through a local
  void RotateGteInPlace() { RotateGte(this); }
  // a - b, all six loads first (racebikes.cpp's, anim.cpp's and particle.cpp's;
  // SetDiff loads as it goes)
  Vector3 *SetDiffLoadsFirst(Vector3 *a, Vector3 *b) {
    long ax = a->vx;
    long ay = a->vy;
    long az = a->vz;
    long bx = b->vx;
    long by = b->vy;
    long bz = b->vz;

    ax -= bx;
    ay -= by;
    az -= bz;
    vx = ax;
    vy = ay;
    vz = az;
    return this;
  }
  Vector3 &operator-=(const Vector3 &a);
  Vector3 &operator+=(int k); // k added to each field
  Vector3 &operator-=(int k); // k taken from each field
  Vector3 &operator>>=(int k);
  Vector3 &operator<<=(int k);

  // The math library's operations giving a new vector (chunk_68), returned by
  // value: an initialisation (Vector3 n = -v) or an operand builds it in
  // place, where an assignment builds a temporary and copies it
  Vector3 operator+(const Vector3 &b) const;
  Vector3 operator-(const Vector3 &b) const;
  Vector3 operator-() const;
  Vector3 operator*(int k) const;
  Vector3 operator/(int k) const;
  Vector3 operator<<(int k) const;
  Vector3 operator>>(int k) const;
  Vector3 Cross(const Vector3 &b) const;                  // the products whole
  Vector3 CrossShift(const Vector3 &b, int sh) const;     // sh bits of fraction
  Vector3 CrossShiftCall(const Vector3 &b, int sh) const; // CrossShift's
  Vector3 PerpY() const; // turned a quarter about y, flat (bike.cpp's)

  // The same, built into this, an existing vector (the result constructed in
  // place, without the copy an assignment makes). Where the original's code
  // builds a result in the slot of a vector declared before, it was written
  // as a new vector declared at its use (`Vector3 d = a - b;`, a freed slot
  // reused by size) or as an operand (`v.Set(a - b)`, `v += s * k`): these
  // are for the sites where neither gives the bytes. `v = a - b` can't: g++
  // 2.91 always builds a by-value result assigned to an existing object in a
  // temporary and copies it (implicit or user operator=, user constructors,
  // -felide-constructors or not, a local, member or global target alike).
  // The original passed the destination straight to the operator's function
  // (its hidden return pointer), which only an initialisation or this form
  // reproduces. A known open point (#1561): plain destination-pointer calls of
  // the same functions match every site but 8, whose chained expressions need
  // a by-value call; inline wrappers either way don't match.
  void SetNeg(const Vector3 &s) { new (this) Vector3(-s); }
  void SetSum(const Vector3 &a, const Vector3 &b) { new (this) Vector3(a + b); }
  void SetDiff(const Vector3 &a, const Vector3 &b) {
    new (this) Vector3(a - b);
  }
  void SetMul(const Vector3 &s, int k) { new (this) Vector3(s * k); }
  inline void SetMul(int k, const Vector3 &s);
  void SetDiv(const Vector3 &s, int k) { new (this) Vector3(s / k); }
  void SetShl(const Vector3 &s, int k) { new (this) Vector3(s << k); }
  void SetShr(const Vector3 &s, int k) { new (this) Vector3(s >> k); }
  void SetCross(const Vector3 &a, const Vector3 &b) {
    new (this) Vector3(a.Cross(b));
  }
  // a x b (4.12) into this: a function filling this and returning it, not
  // a by-value result (CrashBody::Contact's load after it takes $v1, $v0 set)
  Vector3 &SetCrossFix(const Vector3 &a, const Vector3 &b);
  void SetCrossShiftCall(const Vector3 &a, const Vector3 &b, int sh) {
    new (this) Vector3(a.CrossShiftCall(b, sh));
  }
  void SetPerpY(const Vector3 &s) { new (this) Vector3(s.PerpY()); }

  // The math library's operations on one vector (chunks 67-68)
  void SetLength(int s);       // to a length of 1 << s
  void SetExactLength(int sh); // SetLength through ExactLength
  int ExactLength();           // the 64-bit square's root
  // bike.cpp's (chunk_09's head), in fixed point with shift fraction bits:
  // turned to the side by an angle and renormalized; turned about its side
  // and about y by up to 0.3 radians (each angle clamped, its own fraction
  // bits; the roll unused); the cross product with other's y; its y set on
  // the plane through 0 with normal n (4.12, or 26 fraction bits); scaled to
  // len
  void TurnSide(int shift, int angle, int angleShift);
  void TurnLimited(int shift, int pitch, int pitchShift, int yaw, int yawShift,
                   int roll, int rollShift);
  int CrossYShift(Vector3 *other, int shift);
  void PlaneY(Vector3 n);
  void PlaneY26(Vector3 n);
  void ScaleToLength(int len, int shift);
  // Shifted so its largest component has 22 significant bits (render_world.cpp)
  void ShiftTo22Bits();
  u32 LengthSq();                   // or 0xFFFFFFFF past 32 bits
  u32 LengthSq(int n);              // the square shifted right by n
  Vector3 &MulShift(int k, int sh); // times k, shifted right by sh
  Vector3 &MulFix(int k);           // times k (4.12)
  Vector3 &MulFix32(int k);         // times k (4.12), the products in 32 bits
  void Min(const Vector3 &b);       // the smaller of each field and b's
  void Max(const Vector3 &b);       // the larger of each field and b's
  int Dot(const Vector3 &b, int sh) const; // with sh bits of fraction
  int Dot(const Vector3 &b) const;         // 4.12
  inline int DotWhole(Vector3 *b);         // unshifted (racing.cpp's)
  int Length();                            // the square shifted to fit 32 bits
  void Normalize();                        // to a length of 4096
  Vector3 *RotateGte(Vector3 *out);        // through the GTE's rotation
  // RotateGte's body, which Matrix::Rotate inlines too (matrix.cpp)
  inline Vector3 *RotateGteInline(Vector3 *out);
  // Through the GTE's rotation in two halves of 15 bits (worldview.cpp's)
  inline void RotateGteSplit(Vector3 *d);
  int operator==(const Vector3 &b) const;
  int operator!=(const Vector3 &b) const;
};

inline Vector3 Vector3::Make(int x, int y, int z) return v { v.Set(x, y, z); }

// k times s (chunk_68's second copy of operator*, k first)
Vector3 operator*(int k, const Vector3 &s);

inline void Vector3::SetMul(int k, const Vector3 &s) {
  new (this) Vector3(k * s);
}

#endif
