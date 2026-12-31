#include "langimg/vecmath.h"
#include "common.h"
#include "langimg/camera.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/loading.h"
#include "langimg/script.h"
#include "langimg/timer.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgte.h>

/* The vectors (Vector3): minima and maxima, lengths, scales and the
 * operators, and the short vectors' (SVector); the old chunk_67's tail and
 * chunk_68's head, after the random numbers' file (random.cpp); its data is
 * the random numbers' seeds (docs/source_files.md,
 * docs/matching/issue-68-langimg-chunk67.md,
 * docs/matching/issue-69-langimg-chunk68.md). */

/* a = the smaller of a and b, by component. */
void Vector3::Min(const Vector3 &b) {
  vx = ::Min(vx, b.vx);
  vy = ::Min(vy, b.vy);
  vz = ::Min(vz, b.vz);
}

/* a = the larger of a and b, by component. */
void Vector3::Max(const Vector3 &b) {
  vx = ::Max(vx, b.vx);
  vy = ::Max(vy, b.vy);
  vz = ::Max(vz, b.vz);
}

/* v scaled to a length of 4096. */
void Vector3::Normalize() {
  int len = this->Length();

  if (len) {
    int l = (u32)len >> 12;
    int r;

    if (0x3FFFF >= Abs(vx)) {
      r = (vx << 12) / len;
    } else {
      r = vx / l;
    }
    vx = r;
    if (0x3FFFF >= Abs(vy)) {
      r = (vy << 12) / len;
    } else {
      r = vy / l;
    }
    vy = r;
    if (0x3FFFF >= Abs(vz)) {
      r = (vz << 12) / len;
    } else {
      r = vz / l;
    }
    vz = r;
  }
}

// As chunk_68's VecSetLength64 (the same code). The original loads each
// component into one register and copies it into another ($a1, which it is
// used from), the abs taken in the load's register: the next component read
// before the previous one's store into a variable of its own, copied into t
// and its abs back into that variable (a, b, c). The halving into the
// function's r, b and a keeps z's copy, and the call's result through a (r =
// a = ...) keeps x's.
/* v scaled to a length of 1 << s. */
void Vector3::SetLength(int s) {
  int len = this->Length();
  int lim;
  int t, r, a, b, c;

  if (len < 0) {
    len = (u32)len >> 1;
    r = vx >> 1;
    b = vy >> 1;
    a = vz >> 1;
    vx = r;
    vy = b;
    vz = a;
  }
  if (len) {
    lim = 1 << (30 - s);
    a = vx;
    t = a;
    // abs written out: through Abs() the registers differ
    a = (t ^ (t >> 31)) - (t >> 31);
    if (a < lim) {
      r = (t << s) / len;
    } else {
      r = a = MathShlDiv(t, s, len);
    }
    b = vy;
    vx = r;
    t = b;
    b = (t ^ (t >> 31)) - (t >> 31);
    if (b < lim) {
      r = (t << s) / len;
    } else {
      r = a = MathShlDiv(t, s, len);
    }
    c = vz;
    vy = r;
    t = c;
    c = (t ^ (t >> 31)) - (t >> 31);
    if (c < lim) {
      r = (t << s) / len;
    } else {
      r = a = MathShlDiv(t, s, len);
    }
    vz = r;
  }
}

/* The random numbers' seeds (random.cpp's), this file's .data (0x800C8D98)
 */
int gRandSeeds[9] = {
    (int)0x89696798, (int)0xBADEBEAF, 0x39859835, 0x33243094, 0x1A3D5E7F,
    0x45F8A6C1,      0x12345678,      0x25DF9E00, 0x45AC895F,
};

// As chunk_67's VecSetLength (the same code). The original loads each value
// into one register and copies it into another ($a1) before its abs, taken in
// the load's register: the next value read before the previous store into a
// variable of its own, copied into x and its abs back into that variable (a,
// b, c). The halving into the function's r, b and a keeps vz's copy, and the
// call's result through a (r = a = ...) keeps vx's.
/* The vector scaled to a length of 1 << sh, each component shifted left by
 * sh and divided by the length (through MathShlDiv when the shift would
 * overflow). */
void Vector3::SetExactLength(int sh) {
  int n = this->ExactLength();
  int lim;
  int x;
  int r, a, b, c;

  if (n < 0) {
    n = (u32)n >> 1;
    r = vx >> 1;
    b = vy >> 1;
    a = vz >> 1;
    vx = r;
    vy = b;
    vz = a;
  }
  if (n) {
    lim = 1 << (30 - sh);
    a = vx;
    x = a;
    // abs written out: through Abs() the registers differ
    a = (x ^ (x >> 31)) - (x >> 31);
    if (a < lim) {
      r = (x << sh) / n;
    } else {
      r = a = MathShlDiv(x, sh, n);
    }
    b = vy;
    vx = r;
    x = b;
    b = (x ^ (x >> 31)) - (x >> 31);
    if (b < lim) {
      r = (x << sh) / n;
    } else {
      r = a = MathShlDiv(x, sh, n);
    }
    c = vz;
    vy = r;
    x = c;
    c = (x ^ (x >> 31)) - (x >> 31);
    if (c < lim) {
      r = (x << sh) / n;
    } else {
      r = a = MathShlDiv(x, sh, n);
    }
    vz = r;
  }
}

// The high word's copy for the lzc (`addu $v1, $a3, $zero` in the beqz's
// delay slot) is a register variable in $v1, reused for 33 - z: as a pseudo
// CSE folds the copy into b (in or before the if, through an inline, OPAQUE).
// Each other variable is one of the original's registers: l0 the first and
// third squares' low words and the first carry ($v0), c the second's low word
// and the low sum ($a2), s0 the first low sum and the second carry ($a1), b
// the first and third high words and the high sum ($a3), h1 and hs ($v1). The
// three do { } while (0) give local alloc the original's order (a sweep of
// all 256 subsets); without any of them it's 12 to 16 off.
/* The length: a 32-bit square root, the square shifted down to fit. */
int Vector3::Length() {
  u32 n = 0;
  int z;
  u32 l0, h1, s0, k0, hs, b, c;

  SQR64(l0, b, vx);
  SQR64(c, h1, vy);
  s0 = l0 + c;
  hs = b + h1;
  do {
    k0 = s0 < l0;
  } while (0);
  do {
    hs += k0;
  } while (0);
  SQR64(l0, b, vz);
  do {
    c = s0 + l0;
  } while (0);
  hs += b;
  s0 = c < s0;
  b = hs + s0;
  if (b) {
    register u32 t asm("$3") = b;

    GTE_LZC(z, t);
    t = 33 - z;
    n = t & ~1;
    c = (c >> n) | (b << (32 - n));
    n >>= 1;
  }
  return MathSqrt(c) << n;
}

/* The length: the square root of the 64-bit square. */
int Vector3::ExactLength() {
  u32 l, h, l2, h2, h3, s;
  u32 tl, th;
  int r;

  SQR64(l, h, vx);
  SQR64(l2, h2, vy);
  s = l + l2;
  h += h2;
  h2 = h;
  l = s < l;
  h2 += l;
  SQR64(l, h3, vz);
  tl = s + l;
  do {
    h2 += h3;
  } while (0);
  s = tl < s;
  th = h2 + s;
  if (th) {
    r = MathSqrt64(tl, th);
  } else {
    r = MathSqrt(tl);
  }
  return r;
}

// Written as VecLengthSqShr, with the variables merged as the original's
// registers: l2 the second low word and the first carry, l the first low
// word and the second carry, the third low word in a variable of its own.
// The result is a register variable in $a1 (as Vector3::Length's lzc copy, a
// workaround: unpinned, combine merges the copy into the sum), copied
// right after the low sum, and both high sums in do { } while (0).
/* The squared length, or 0xFFFFFFFF past 32 bits. */
u32 Vector3::LengthSq() {
  u32 l, h, l2, h2, l3, s, tl;
  register u32 r asm("$5");

  SQR64(l, h, vx);
  SQR64(l2, h2, vy);
  s = l + l2;
  do {
    h += h2;
    h2 = h;
  } while (0);
  l2 = s < l;
  h2 += l2;
  SQR64(l3, h, vz);
  tl = s + l3;
  r = tl;
  do {
    h2 += h;
  } while (0);
  l = tl < s;
  h2 += l;
  if (h2) {
    r = (u32)-1;
  }
  return r;
}

// The variables merged as the original's registers: l the first and third
// low words, r the second and the result, s the first low sum and the second
// carry; the third's high word added in do { } while (0).
/* The squared length shifted right by n, or 0xFFFFFFFF past 32 bits. */
u32 Vector3::LengthSq(int n) {
  u32 l, h0, r, h1, s, hs, k, c;

  SQR64(l, h0, vx);
  SQR64(r, h1, vy);
  s = l + r;
  hs = h0 + h1;
  k = s < l;
  hs += k;
  SQR64(l, h0, vz);
  c = s + l;
  do {
    hs += h0;
  } while (0);
  s = c < s;
  hs += s;
  r = (c >> n) | (hs << (32 - n));
  hs >>= n;
  if (hs) {
    r = (u32)-1;
  }
  return r;
}

Vector3 &Vector3::MulShift(int k, int sh) {
  vx = MULSHIFT(vx, k, sh);
  vy = MULSHIFT(vy, k, sh);
  vz = MULSHIFT(vz, k, sh);
  return *this;
}

Vector3 &Vector3::MulFix32(int k) {
  vx = (vx * k) >> 12;
  vy = (vy * k) >> 12;
  vz = (vz * k) >> 12;
  return *this;
}

Vector3 &Vector3::MulFix(int k) {
  vx = MULSHIFT(vx, k, 12);
  vy = MULSHIFT(vy, k, 12);
  vz = MULSHIFT(vz, k, 12);
  return *this;
}

Vector3 &Vector3::operator*=(int k) {
  vx *= k;
  vy *= k;
  vz *= k;
  return *this;
}

Vector3 &Vector3::operator/=(int k) {
  int x = vx / k;
  int y = vy / k;
  int z = vz / k;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 operator*(int k, const Vector3 &s) return d {
  d.vx = k * s.vx;
  d.vy = k * s.vy;
  d.vz = k * s.vz;
}

Vector3 Vector3::operator*(int k) const return d {
  d.vx = k * vx;
  d.vy = k * vy;
  d.vz = k * vz;
}

Vector3 Vector3::operator/(int k) const return d {
  d.vx = vx / k;
  d.vy = vy / k;
  d.vz = vz / k;
}

Vector3 Vector3::operator-() const return d {
  long x = vx;
  long y = vy;
  long z = vz;

  x = -x;
  y = -y;
  z = -z;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}

Vector3 &Vector3::operator+=(const Vector3 &a) {
  long x = vx;
  long y = vy;
  long z = vz;

  x += a.vx;
  y += a.vy;
  z += a.vz;
  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 &Vector3::operator+=(int k) {
  int x = vx + k;
  int y = vy + k;
  int z = vz + k;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 &Vector3::operator-=(const Vector3 &a) {
  long x = vx;
  long y = vy;
  long z = vz;

  x -= a.vx;
  y -= a.vy;
  z -= a.vz;
  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 &Vector3::operator-=(int k) {
  int x = vx - k;
  int y = vy - k;
  int z = vz - k;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 Vector3::operator+(const Vector3 &b) const return d {
  long x = vx;
  long y = vy;
  long z = vz;

  x += b.vx;
  y += b.vy;
  z += b.vz;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}

Vector3 Vector3::operator-(const Vector3 &b) const return d {
  long x = vx;
  long y = vy;
  long z = vz;

  x -= b.vx;
  y -= b.vy;
  z -= b.vz;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}

/* The cross product (4.12). */
Vector3 &Vector3::SetCrossFix(const Vector3 &a, const Vector3 &b) {
  vx = MULSHIFT(a.vy, b.vz, 12) - MULSHIFT(a.vz, b.vy, 12);
  vy = MULSHIFT(a.vz, b.vx, 12) - MULSHIFT(a.vx, b.vz, 12);
  vz = MULSHIFT(a.vx, b.vy, 12) - MULSHIFT(a.vy, b.vx, 12);
  return *this;
}

/* The cross product, with sh bits of fraction. */
Vector3 Vector3::CrossShift(const Vector3 &b, int sh) const return d {
  d.vx = MULSHIFT(vy, b.vz, sh) - MULSHIFT(vz, b.vy, sh);
  d.vy = MULSHIFT(vz, b.vx, sh) - MULSHIFT(vx, b.vz, sh);
  d.vz = MULSHIFT(vx, b.vy, sh) - MULSHIFT(vy, b.vx, sh);
}

Vector3 Vector3::CrossShiftCall(const Vector3 &b, int sh) const {
  return CrossShift(b, sh);
}

/* The dot product (4.12). */
int Vector3::Dot(const Vector3 &b) const {
  int r = MULSHIFT(vx, b.vx, 12) + MULSHIFT(vy, b.vy, 12);

  r += MULSHIFT(vz, b.vz, 12);
  return r;
}

/* The dot product, with sh bits of fraction. */
int Vector3::Dot(const Vector3 &b, int sh) const {
  return MULSHIFT(vx, b.vx, sh) + MULSHIFT(vy, b.vy, sh) +
         MULSHIFT(vz, b.vz, sh);
}

/* The cross product. */
Vector3 Vector3::Cross(const Vector3 &b) const return d {
  d.vx = vy * b.vz - vz * b.vy;
  d.vy = vz * b.vx - vx * b.vz;
  d.vz = vx * b.vy - vy * b.vx;
}

Vector3 &Vector3::operator>>=(int k) {
  int x = vx >> k;
  int y = vy >> k;
  int z = vz >> k;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 &Vector3::operator<<=(int k) {
  int x = vx << k;
  int y = vy << k;
  int z = vz << k;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 Vector3::operator<<(int k) const return d {
  long x = vx;
  long y = vy;
  long z = vz;

  x <<= k;
  y <<= k;
  z <<= k;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}

Vector3 Vector3::operator>>(int k) const return d {
  long x = vx;
  long y = vy;
  long z = vz;

  x >>= k;
  y >>= k;
  z >>= k;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}

int Vector3::operator==(const Vector3 &b) const {
  return vx == b.vx && vy == b.vy && vz == b.vz;
}

int Vector3::operator!=(const Vector3 &b) const {
  return vx != b.vx || vy != b.vy || vz != b.vz;
}

SVector &SVector::operator+=(const SVector &a) {
  int x = vx;
  int y = vy;
  int z = vz;

  x += a.vx;
  y += a.vy;
  z += a.vz;
  vx = x;
  vy = y;
  vz = z;
  return *this;
}

SVector SVector::operator+(const SVector &b) const return d {
  int x = vx;
  int y = vy;
  int z = vz;

  x += b.vx;
  y += b.vy;
  z += b.vz;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}

SVector SVector::operator-(const SVector &b) const return d {
  int x = vx;
  int y = vy;
  int z = vz;

  x -= b.vx;
  y -= b.vy;
  z -= b.vz;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}
