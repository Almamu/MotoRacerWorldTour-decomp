#include "langimg/vecmath.h"
#include "common.h"
#include "langimg/camera.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/loading.h"
#include "langimg/script.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgte.h>

/* The vectors (Vector3): minima and maxima, lengths, scales and the
 * operators, and the short vectors' (SVector); the old chunk_67's tail and
 * chunk_68's head, after the random numbers' file (random.cpp); its data is
 * the random numbers' seeds (docs/source_files.md,
 * docs/matching/issue-68-langimg-chunk67.md,
 * docs/matching/issue-69-langimg-chunk68.md). */

/* This = the smaller of this and other, by component. */
void Vector3::Min(const Vector3 &other) {
  vx = ::Min(vx, other.vx);
  vy = ::Min(vy, other.vy);
  vz = ::Min(vz, other.vz);
}

/* This = the larger of this and other, by component. */
void Vector3::Max(const Vector3 &other) {
  vx = ::Max(vx, other.vx);
  vy = ::Max(vy, other.vy);
  vz = ::Max(vz, other.vz);
}

/* The vector scaled to a length of ONE; components up to 0x3FFFF are shifted
 * by 12 before the division (they don't overflow), larger ones are divided by
 * the length's integer part. */
void Vector3::Normalize() {
  int length = this->Length();

  if (length) {
    int lengthInt = (u32)length >> 12;
    int component;

    if (0x3FFFF >= Abs(vx)) {
      component = (vx << 12) / length;
    } else {
      component = vx / lengthInt;
    }
    vx = component;
    if (0x3FFFF >= Abs(vy)) {
      component = (vy << 12) / length;
    } else {
      component = vy / lengthInt;
    }
    vy = component;
    if (0x3FFFF >= Abs(vz)) {
      component = (vz << 12) / length;
    } else {
      component = vz / lengthInt;
    }
    vz = component;
  }
}

// As chunk_68's Vector3::SetExactLength (the same code). The original loads
// each component into one register and copies it into another ($a1, which it is
// used from), the abs taken in the load's register: the next component read
// before the previous one's store into a variable of its own, copied into
// component and its abs back into that variable (absX, absY, absZ). The halving
// into the function's scaled, absY and absX keeps z's copy, and the call's
// result through absX (scaled = absX = ...) keeps x's.
/* The vector scaled to a length of 1 << shift. */
void Vector3::SetLength(int shift) {
  int length = this->Length();
  int limit;
  int component, scaled, absX, absY, absZ;

  if (length < 0) {
    length = (u32)length >> 1;
    scaled = vx >> 1;
    absY = vy >> 1;
    absX = vz >> 1;
    vx = scaled;
    vy = absY;
    vz = absX;
  }
  if (length) {
    limit = 1 << (30 - shift);
    absX = vx;
    component = absX;
    // abs written out: through Abs() the registers differ
    absX = (component ^ (component >> 31)) - (component >> 31);
    if (absX < limit) {
      scaled = (component << shift) / length;
    } else {
      scaled = absX = MathShlDiv(component, shift, length);
    }
    absY = vy;
    vx = scaled;
    component = absY;
    absY = (component ^ (component >> 31)) - (component >> 31);
    if (absY < limit) {
      scaled = (component << shift) / length;
    } else {
      scaled = absX = MathShlDiv(component, shift, length);
    }
    absZ = vz;
    vy = scaled;
    component = absZ;
    absZ = (component ^ (component >> 31)) - (component >> 31);
    if (absZ < limit) {
      scaled = (component << shift) / length;
    } else {
      scaled = absX = MathShlDiv(component, shift, length);
    }
    vz = scaled;
  }
}

/* The random numbers' seeds (random.cpp's), this file's .data (0x800C8D98)
 */
int gRandSeeds[RANDOM_SEED_COUNT] = {
    (int)0x89696798, (int)0xBADEBEAF, 0x39859835, 0x33243094, 0x1A3D5E7F,
    0x45F8A6C1,      0x12345678,      0x25DF9E00, 0x45AC895F,
};

// As chunk_67's Vector3::SetLength (the same code). The original loads each
// value into one register and copies it into another ($a1) before its abs,
// taken in the load's register: the next value read before the previous store
// into a variable of its own, copied into component and its abs back into that
// variable (absX, absY, absZ). The halving into the function's scaled, absY and
// absX keeps vz's copy, and the call's result through absX (scaled = absX =
// ...) keeps vx's.
/* The vector scaled to a length of 1 << shift, each component shifted left by
 * shift and divided by the length (through MathShlDiv when the shift would
 * overflow). */
void Vector3::SetExactLength(int shift) {
  int length = this->ExactLength();
  int limit;
  int component;
  int scaled, absX, absY, absZ;

  if (length < 0) {
    length = (u32)length >> 1;
    scaled = vx >> 1;
    absY = vy >> 1;
    absX = vz >> 1;
    vx = scaled;
    vy = absY;
    vz = absX;
  }
  if (length) {
    limit = 1 << (30 - shift);
    absX = vx;
    component = absX;
    // abs written out: through Abs() the registers differ
    absX = (component ^ (component >> 31)) - (component >> 31);
    if (absX < limit) {
      scaled = (component << shift) / length;
    } else {
      scaled = absX = MathShlDiv(component, shift, length);
    }
    absY = vy;
    vx = scaled;
    component = absY;
    absY = (component ^ (component >> 31)) - (component >> 31);
    if (absY < limit) {
      scaled = (component << shift) / length;
    } else {
      scaled = absX = MathShlDiv(component, shift, length);
    }
    absZ = vz;
    vy = scaled;
    component = absZ;
    absZ = (component ^ (component >> 31)) - (component >> 31);
    if (absZ < limit) {
      scaled = (component << shift) / length;
    } else {
      scaled = absX = MathShlDiv(component, shift, length);
    }
    vz = scaled;
  }
}

// The high word's copy for the lzc (`addu $v1, $a3, $zero` in the beqz's
// delay slot) is a register variable in $v1, reused for 33 - zeros: as a pseudo
// CSE folds the copy into high (in or before the if, through an inline,
// OPAQUE). Each other variable is one of the original's registers: squareLow
// the first and third squares' low words and the first carry ($v0), low the
// second's low word and the low sum ($a2), sumLow the first low sum and the
// second carry ($a1), high the first and third high words and the high sum
// ($a3), squareHigh and sumHigh ($v1). The three do { } while (0) give local
// alloc the original's order (a sweep of all 256 subsets); without any of them
// it's 12 to 16 off.
/* The length: a 32-bit square root, the square shifted down to fit. */
int Vector3::Length() {
  u32 shift = 0;
  int zeros;
  u32 squareLow, squareHigh, sumLow, carry, sumHigh, high, low;

  SQR64(squareLow, high, vx);
  SQR64(low, squareHigh, vy);
  sumLow = squareLow + low;
  sumHigh = high + squareHigh;
  do {
    carry = sumLow < squareLow;
  } while (0);
  do {
    sumHigh += carry;
  } while (0);
  SQR64(squareLow, high, vz);
  do {
    low = sumLow + squareLow;
  } while (0);
  sumHigh += high;
  sumLow = low < sumLow;
  high = sumHigh + sumLow;
  if (high) {
    register u32 highCopy asm("$3") = high;

    GTE_LZC(zeros, highCopy);
    highCopy = 33 - zeros;
    shift = highCopy & ~1;
    low = (low >> shift) | (high << (32 - shift));
    shift >>= 1;
  }
  return MathSqrt(low) << shift;
}

/* The length: the square root of the 64-bit square. */
int Vector3::ExactLength() {
  u32 xLow, xHigh, yLow, sumHigh, zHigh, sumLow;
  u32 totalLow, totalHigh;
  int length;

  SQR64(xLow, xHigh, vx);
  SQR64(yLow, sumHigh, vy);
  sumLow = xLow + yLow;
  xHigh += sumHigh;
  sumHigh = xHigh;
  xLow = sumLow < xLow;
  sumHigh += xLow;
  SQR64(xLow, zHigh, vz);
  totalLow = sumLow + xLow;
  do {
    sumHigh += zHigh;
  } while (0);
  sumLow = totalLow < sumLow;
  totalHigh = sumHigh + sumLow;
  if (totalHigh) {
    length = MathSqrt64(totalLow, totalHigh);
  } else {
    length = MathSqrt(totalLow);
  }
  return length;
}

// Written as Vector3::LengthSq(n), with the variables merged as the original's
// registers: yLow the second low word and the first carry, xLow the first low
// word and the second carry, the third low word in a variable of its own.
// The result is a register variable in $a1 (as Vector3::Length's lzc copy, a
// workaround: unpinned, combine merges the copy into the sum), copied
// right after the low sum, and both high sums in do { } while (0).
/* The squared length, or 0xFFFFFFFF past 32 bits. */
u32 Vector3::LengthSq() {
  u32 xLow, high, yLow, sumHigh, zLow, sumLow, totalLow;
  register u32 result asm("$5");

  SQR64(xLow, high, vx);
  SQR64(yLow, sumHigh, vy);
  sumLow = xLow + yLow;
  do {
    high += sumHigh;
    sumHigh = high;
  } while (0);
  yLow = sumLow < xLow;
  sumHigh += yLow;
  SQR64(zLow, high, vz);
  totalLow = sumLow + zLow;
  result = totalLow;
  do {
    sumHigh += high;
  } while (0);
  xLow = totalLow < sumLow;
  sumHigh += xLow;
  if (sumHigh) {
    result = (u32)-1;
  }
  return result;
}

// The variables merged as the original's registers: low the first and third
// low words, result the second and the result, sumLow the first low sum and the
// second carry; the third's high word added in do { } while (0).
/* The squared length shifted right by shift, or 0xFFFFFFFF past 32 bits. */
u32 Vector3::LengthSq(int shift) {
  u32 low, high, result, yHigh, sumLow, sumHigh, carry, totalLow;

  SQR64(low, high, vx);
  SQR64(result, yHigh, vy);
  sumLow = low + result;
  sumHigh = high + yHigh;
  carry = sumLow < low;
  sumHigh += carry;
  SQR64(low, high, vz);
  totalLow = sumLow + low;
  do {
    sumHigh += high;
  } while (0);
  sumLow = totalLow < sumLow;
  sumHigh += sumLow;
  result = (totalLow >> shift) | (sumHigh << (32 - shift));
  sumHigh >>= shift;
  if (sumHigh) {
    result = (u32)-1;
  }
  return result;
}

Vector3 &Vector3::MulShift(int factor, int shift) {
  vx = MULSHIFT(vx, factor, shift);
  vy = MULSHIFT(vy, factor, shift);
  vz = MULSHIFT(vz, factor, shift);
  return *this;
}

Vector3 &Vector3::MulFix32(int factor) {
  vx = (vx * factor) >> 12;
  vy = (vy * factor) >> 12;
  vz = (vz * factor) >> 12;
  return *this;
}

Vector3 &Vector3::MulFix(int factor) {
  vx = MULSHIFT(vx, factor, 12);
  vy = MULSHIFT(vy, factor, 12);
  vz = MULSHIFT(vz, factor, 12);
  return *this;
}

Vector3 &Vector3::operator*=(int factor) {
  vx *= factor;
  vy *= factor;
  vz *= factor;
  return *this;
}

Vector3 &Vector3::operator/=(int divisor) {
  int x = vx / divisor;
  int y = vy / divisor;
  int z = vz / divisor;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 operator*(int factor, const Vector3 &vector) return result {
  result.vx = factor * vector.vx;
  result.vy = factor * vector.vy;
  result.vz = factor * vector.vz;
}

Vector3 Vector3::operator*(int factor) const return result {
  result.vx = factor * vx;
  result.vy = factor * vy;
  result.vz = factor * vz;
}

Vector3 Vector3::operator/(int divisor) const return result {
  result.vx = vx / divisor;
  result.vy = vy / divisor;
  result.vz = vz / divisor;
}

Vector3 Vector3::operator-() const return result {
  long x = vx;
  long y = vy;
  long z = vz;

  x = -x;
  y = -y;
  z = -z;
  result.vx = x;
  result.vy = y;
  result.vz = z;
}

Vector3 &Vector3::operator+=(const Vector3 &other) {
  long x = vx;
  long y = vy;
  long z = vz;

  x += other.vx;
  y += other.vy;
  z += other.vz;
  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 &Vector3::operator+=(int amount) {
  int x = vx + amount;
  int y = vy + amount;
  int z = vz + amount;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 &Vector3::operator-=(const Vector3 &other) {
  long x = vx;
  long y = vy;
  long z = vz;

  x -= other.vx;
  y -= other.vy;
  z -= other.vz;
  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 &Vector3::operator-=(int amount) {
  int x = vx - amount;
  int y = vy - amount;
  int z = vz - amount;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 Vector3::operator+(const Vector3 &other) const return result {
  long x = vx;
  long y = vy;
  long z = vz;

  x += other.vx;
  y += other.vy;
  z += other.vz;
  result.vx = x;
  result.vy = y;
  result.vz = z;
}

Vector3 Vector3::operator-(const Vector3 &other) const return result {
  long x = vx;
  long y = vy;
  long z = vz;

  x -= other.vx;
  y -= other.vy;
  z -= other.vz;
  result.vx = x;
  result.vy = y;
  result.vz = z;
}

/* The cross product (4.12). */
Vector3 &Vector3::SetCrossFix(const Vector3 &left, const Vector3 &right) {
  vx = MULSHIFT(left.vy, right.vz, 12) - MULSHIFT(left.vz, right.vy, 12);
  vy = MULSHIFT(left.vz, right.vx, 12) - MULSHIFT(left.vx, right.vz, 12);
  vz = MULSHIFT(left.vx, right.vy, 12) - MULSHIFT(left.vy, right.vx, 12);
  return *this;
}

/* The cross product, with shift bits of fraction. */
Vector3 Vector3::CrossShift(const Vector3 &other, int shift) const
    return result {
  result.vx = MULSHIFT(vy, other.vz, shift) - MULSHIFT(vz, other.vy, shift);
  result.vy = MULSHIFT(vz, other.vx, shift) - MULSHIFT(vx, other.vz, shift);
  result.vz = MULSHIFT(vx, other.vy, shift) - MULSHIFT(vy, other.vx, shift);
}

Vector3 Vector3::CrossShiftCall(const Vector3 &other, int shift) const {
  return CrossShift(other, shift);
}

/* The dot product (4.12). */
int Vector3::Dot(const Vector3 &other) const {
  int sum = MULSHIFT(vx, other.vx, 12) + MULSHIFT(vy, other.vy, 12);

  sum += MULSHIFT(vz, other.vz, 12);
  return sum;
}

/* The dot product, with shift bits of fraction. */
int Vector3::Dot(const Vector3 &other, int shift) const {
  return MULSHIFT(vx, other.vx, shift) + MULSHIFT(vy, other.vy, shift) +
         MULSHIFT(vz, other.vz, shift);
}

/* The cross product. */
Vector3 Vector3::Cross(const Vector3 &other) const return result {
  result.vx = vy * other.vz - vz * other.vy;
  result.vy = vz * other.vx - vx * other.vz;
  result.vz = vx * other.vy - vy * other.vx;
}

Vector3 &Vector3::operator>>=(int shift) {
  int x = vx >> shift;
  int y = vy >> shift;
  int z = vz >> shift;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 &Vector3::operator<<=(int shift) {
  int x = vx << shift;
  int y = vy << shift;
  int z = vz << shift;

  vx = x;
  vy = y;
  vz = z;
  return *this;
}

Vector3 Vector3::operator<<(int shift) const return result {
  long x = vx;
  long y = vy;
  long z = vz;

  x <<= shift;
  y <<= shift;
  z <<= shift;
  result.vx = x;
  result.vy = y;
  result.vz = z;
}

Vector3 Vector3::operator>>(int shift) const return result {
  long x = vx;
  long y = vy;
  long z = vz;

  x >>= shift;
  y >>= shift;
  z >>= shift;
  result.vx = x;
  result.vy = y;
  result.vz = z;
}

int Vector3::operator==(const Vector3 &other) const {
  return vx == other.vx && vy == other.vy && vz == other.vz;
}

int Vector3::operator!=(const Vector3 &other) const {
  return vx != other.vx || vy != other.vy || vz != other.vz;
}

SVector &SVector::operator+=(const SVector &other) {
  int x = vx;
  int y = vy;
  int z = vz;

  x += other.vx;
  y += other.vy;
  z += other.vz;
  vx = x;
  vy = y;
  vz = z;
  return *this;
}

SVector SVector::operator+(const SVector &other) const return result {
  int x = vx;
  int y = vy;
  int z = vz;

  x += other.vx;
  y += other.vy;
  z += other.vz;
  result.vx = x;
  result.vy = y;
  result.vz = z;
}

SVector SVector::operator-(const SVector &other) const return result {
  int x = vx;
  int y = vy;
  int z = vz;

  x -= other.vx;
  y -= other.vy;
  z -= other.vz;
  result.vx = x;
  result.vy = y;
  result.vz = z;
}
