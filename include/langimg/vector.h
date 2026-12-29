#ifndef LANGIMG_VECTOR_H
#define LANGIMG_VECTOR_H

// A position or a direction: three words (psyq.h's VECTOR without the pad).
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
  Vector3 &operator-=(const Vector3 &a);
  Vector3 &operator>>=(int k);
  Vector3 &operator<<=(int k);

  // The math library's operations on one vector (chunks 67-68)
  void SetLength(int s);            // to a length of 1 << s
  void SetLength64(int sh);         // SetLength through Length64
  int Length64();                   // through a 64-bit square
  u32 LengthSq();                   // or 0xFFFFFFFF past 32 bits
  u32 LengthSqShr(int n);           // the square shifted right by n
  Vector3 *MulShift(int k, int sh); // times k, shifted right by sh
  Vector3 *MulFix(int k);           // times k (4.12)
  Vector3 *AddScalar(int k);        // k added to each field
  Vector3 *SubScalar(int k);        // k taken from each field
  Vector3 *MulFix32(int k);         // times k (4.12), the products in 32 bits
  void Min(const Vector3 &b);       // the smaller of each field and b's
  void Max(const Vector3 &b);       // the larger of each field and b's
  int Dot(const Vector3 &b, int sh) const; // with sh bits of fraction
  int operator==(const Vector3 &b) const;
  int operator!=(const Vector3 &b) const;
};

#endif
