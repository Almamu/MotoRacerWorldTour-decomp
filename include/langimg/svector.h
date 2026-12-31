#ifndef LANGIMG_SVECTOR_H
#define LANGIMG_SVECTOR_H

#include "common.h"
#include "langimg/vector.h"
#include <libgte.h>

struct Matrix; // matrix.h

// Three shorts, a point of a model or a set of angles (4096 a turn): libgte's
// SVECTOR (passed to libgte as one), with the game's helpers as members. The
// math library's are in vecmath.cpp (chunk_68).
struct SVector : SVECTOR {
  // Set to (x, y, z)
  void Set(int x, int y, int z) {
    vx = x;
    vy = y;
    vz = z;
  }
  // s's words as shorts, all three read first (FromVector's code, inlined)
  void Set(const Vector3 &s) {
    int x = s.vx;
    int y = s.vy;
    int z = s.vz;

    vx = x;
    vy = y;
    vz = z;
  }
  // A copy of s, its three fields read first
  void Set(const SVector &s) {
    int x = s.vx;
    int y = s.vy;
    int z = s.vz;

    vx = x;
    vy = y;
    vz = z;
  }
  // Its shorts widened into d, all three read first
  void ToVector(Vector3 &d) const {
    int x = vx;
    int y = vy;
    int z = vz;

    d.vx = x;
    d.vy = y;
    d.vz = z;
  }
  // The three fields set to k in one chained assignment (z stored first)
  void SetAll(int k) { vx = vy = vz = k; }
  // Zeroed, x first
  void Zero() {
    vx = 0;
    vy = 0;
    vz = 0;
  }

  // As angles: a turn about y alone, x and z cleared first
  void SetYaw(int y) {
    vx = 0;
    vz = 0;
    vy = y;
  }
  // Shifted right or left by k, all three read first
  void operator>>=(int k) {
    int x = vx;
    int y = vy;
    int z = vz;

    vx = x >> k;
    vy = y >> k;
    vz = z >> k;
  }
  void operator<<=(int k) {
    int x = vx;
    int y = vy;
    int z = vz;

    vx = x << k;
    vy = y << k;
    vz = z << k;
  }
  // Whether it differs from b
  int operator!=(const SVector &b) const {
    return vx != b.vx || vy != b.vy || vz != b.vz;
  }
  // a taken away, in place; a added, in place (operator+='s code, inlined);
  // set to a + b: each written as chunk_68's operator+= (each component read
  // into an int first)
  SVector &operator-=(const SVector &a) {
    int x = vx;
    int y = vy;
    int z = vz;

    x -= a.vx;
    y -= a.vy;
    z -= a.vz;
    vx = x;
    vy = y;
    vz = z;
    return *this;
  }
  void Add(const SVector &a) {
    int x = vx;
    int y = vy;
    int z = vz;

    x += a.vx;
    y += a.vy;
    z += a.vz;
    vx = x;
    vy = y;
    vz = z;
  }
  void SetSum(const SVector &a, const SVector &b) {
    int x = a.vx;
    int y = a.vy;
    int z = a.vz;

    x += b.vx;
    y += b.vy;
    z += b.vz;
    vx = x;
    vy = y;
    vz = z;
  }

  // s's position as shorts: an inline the game calls rather than inlines, its
  // body in langimg/vecmath_late.h, which a file using it includes at its end
  inline void FromVector(const Vector3 &s);
  // The rotation matrix of these angles, through an inline of its own
  // (rider.cpp's: m's address goes to Matrix::RotationXYZ straight, not kept
  // for its later uses)
  inline void ToMatrix(Matrix *m);
  // (0, 0, -0x1000) turned by these angles into d, through a matrix of its own
  // (racestep.cpp's; Matrix::ForwardOf with the matrix the caller's)
  inline void Forward(Vector3 *d);
  // The angles of m relative to n, through a and b (crashbody.cpp's)
  inline void FromRelative(Matrix *a, Matrix *b, Matrix *m, Matrix *n);

  // The math library's (chunk_68): a added in place, returning *this; the sum
  // and difference returned by value
  SVector &operator+=(const SVector &a);
  SVector operator+(const SVector &b) const;
  SVector operator-(const SVector &b) const;
};

#endif
