#include "langimg/matrix.h"
#include "langimg/vecmath.h"
#include "mulshift.h"
#include <inline_c.h>

/* The math's helpers (64-bit divisions and square roots) and the matrices
 * (Matrix): looks, rotations, transposes, inverses, angles and products, and
 * a vector through the GTE's rotation (Vector3::RotateGte, the matrices'
 * inline); GCC 2.91.66, -G1024, split addresses, -fmove-all-movables
 * -fwritable-strings, after the script's file (script.cpp)
 * (docs/source_files.md, docs/matching/issue-68-langimg-chunk67.md). */

extern u16 gAcosTable[]; // an arc cosine table

/* A 64-bit value (lo, hi) divided by a 32-bit one, 16 bits at a time: the
 * divisor rounded up to its top half for the estimates, the estimate's
 * product taken off in 64 bits. */
int MathDiv64(u32 lo, u32 hi, u32 d) {
  int n = 2;
  u32 dh = (d >> 16) + ((d & 0xFFFF) != 0);
  u32 q = 0;

  while (!(hi >> 16) && n) {
    hi = (hi << 16) | (lo >> 16);
    lo <<= 16;
    n--;
  }
  while (n || hi >= d) {
    if (hi >= d) {
      u32 x;

      DIVU(hi, d);
      MFLO(x);
      q += x;
      MFHI(hi);
      if (n) {
        if (!(hi >> 16)) {
          hi = (hi << 16) | (lo >> 16);
          lo <<= 16;
          n--;
        }
        q <<= 16;
      }
    } else {
      u32 t;
      u32 pl, ph;
      int s;

      DIVU(hi, dh);
      MFLO(t);
      MULTU(t << 16, d);
      q += t;
      MFLO(pl);
      MFHI(ph);
      hi -= ph;
      hi -= lo < pl;
      lo -= pl;
      s = 0;
      if (!(hi >> 16) && n) {
        hi = (hi << 16) | (lo >> 16);
        lo <<= 16;
        n--;
        s = 1;
      }
      if (s && n && hi < d) {
        q <<= 16;
      }
    }
  }
  return q;
}

/* (a << s) / b through a 64-bit division. The magnitude is shifted in place
 * after the high word is taken: the high word is computed first and the low
 * one goes straight into the argument register. */
int MathShlDiv(int a, int s, int b) {
  int nb = b >> 31;
  int na;
  int r;

  if (nb) {
    b = -b;
  }
  na = a >> 31;
  if (na) {
    a = -a;
  }
  {
    u32 hi = (u32)a >> (32 - s);

    a <<= s;
    r = MathDiv64(a, hi, b);
  }
  if (na != nb) {
    r = -r;
  }
  return r;
}

/* A square root, rounded, by pairs of bits from the GTE's leading zeros. */
int MathSqrt(int x) {
  u32 v;
  u32 r;
  u32 rem;
  int n;

  if ((u32)x < 2) {
    return x;
  }
  v = x;
  r = 0;
  rem = 0;
  n = 15;
  if (x >= 0) {
    int z;
    GTE_LZC(z, x);
    z /= 2;
    n -= z;
    v = x << (z * 2);
  }
  do {
    u32 t;
    rem = (rem << 2) | (v >> 30);
    r <<= 1;
    t = (r << 1) + 1;
    v <<= 2;
    if (rem >= t) {
      r++;
      rem -= t;
    }
  } while (--n != -1);
  if (x - r * r >= r - 1) {
    r++;
  }
  return r;
}

/* A 64-bit value's square root (lo, hi), rounded, two bits a pass from the
 * GTE's leading zeros: 30 passes on a 32-bit remainder, then two on 64. */
int MathSqrt64(u32 lo, u32 hi) {
  u32 xl;
  u32 xh;
  u32 rh;
  u32 rl;
  u32 r;
  int n;

  if (lo < 2 && !hi) {
    return lo;
  }
  xl = lo;
  xh = hi;
  rh = 0;
  rl = 0;
  r = 0;
  n = 29;
  if ((int)xh >= 0) {
    int z;

    GTE_LZC(z, xh);
    z /= 2;
    n -= z;
    xh = (xh << (z * 2)) | (xl >> (32 - z * 2));
    xl <<= z * 2;
  }
  do {
    u32 t;

    rl = (rl << 2) | (xh >> 30);
    xh = (xh << 2) | (xl >> 30);
    r <<= 1;
    t = (r << 1) + 1;
    xl <<= 2;
    if (rl >= t) {
      r++;
      rl -= t;
    }
  } while (--n != -1);
  n = 1;
  do {
    u32 tl, th, s;

    rh = (rh << 2) | (rl >> 30);
    rl = (rl << 2) | (xh >> 30);
    r <<= 1;
    s = r << 1;
    th = s < r;
    tl = s + 1;
    th += tl < s;
    xh <<= 2;
    if (rh != th ? rh >= th : rl >= tl) {
      r++;
      rh -= th;
      rh -= rl < tl;
      rl -= tl;
    }
  } while (--n != -1);
  if (r != (u32)-1) {
    u32 m = r - 1;

    SQRU64(xl, xh, r);
    xh = hi - xh;
    xh -= lo < xl;
    xl = lo - xl;
    if (xh || xl >= m) {
      r++;
    }
  }
  return r;
}

/* A matrix looking from a to b, y up. */
Matrix *Matrix::LookAt(Vector3 *a, Vector3 *b) {
  Vector3 z;
  Vector3 x;
  Vector3 y;

  z.Set(*b - *a);
  z.Normalize();
  x.Set(Vector3::Make(0, 0x1000, 0).Cross(z));
  x.Normalize();
  y.Set(z.Cross(x));
  y.Normalize();
  this->t[2] = 0;
  this->t[1] = 0;
  this->t[0] = 0;
  this->m[0][0] = x.vx;
  this->m[1][0] = x.vy;
  this->m[2][0] = x.vz;
  this->m[0][1] = y.vx;
  this->m[1][1] = y.vy;
  this->m[2][1] = y.vz;
  this->m[0][2] = z.vx;
  this->m[1][2] = z.vy;
  this->m[2][2] = z.vz;
  return this;
}

/* The rotation matrix from three angles (4096 a turn), its products of sines
 * and cosines through the GTE's gpf and op and the multiplier. */
void Matrix::RotationXYZ(int ax, int ay, int az) {
  int r4;
  int r5;
  short (*t)[2] = rcossin_tbl;
  short *e;
  int sx, cx, sy, cy, sz, cz;
  int v, w;
  u32 p;

  e = t[ax & 0xFFF];
  cx = e[1];
  sx = e[0];
  e = t[ay & 0xFFF];
  cy = e[1];
  sy = e[0];
  e = t[az & 0xFFF];
  cz = e[1];
  sz = e[0];
  MULT(sx, sy);
  GTE_MTC2(cy, 8);
  GTE_MTC2(cz, 9);
  GTE_MTC2(-sz, 10);
  GTE_MTC2(-sx, 11);
  gte_gpf12();
  this->m[0][2] = sy;
  GTE_MFC2(r4, 9);
  GTE_MFC2(r5, 10);
  GTE_MFC2(w, 11);
  MFLO(p);
  v = p >> 12;
  GTE_MTC2(cx, 9);
  MULT(cx, sy);
  GTE_MTC2(-v, 10);
  GTE_MTC2(sz, 11);
  GTE_CTC2(v, 0);
  GTE_CTC2(cx, 2);
  GTE_CTC2(cz, 4);
  gte_op12();
  this->m[0][0] = r4;
  this->m[0][1] = r5;
  this->m[1][2] = w;
  GTE_MFC2(r4, 9);
  GTE_MFC2(r5, 10);
  MFLO(p);
  v = p >> 12;
  GTE_MTC2(sx, 9);
  MULT(cx, cy);
  GTE_MTC2(v, 10);
  GTE_MTC2(sz, 11);
  GTE_CTC2(-v, 0);
  GTE_CTC2(sx, 2);
  gte_op12();
  this->m[1][0] = r4;
  this->m[1][1] = r5;
  GTE_MFC2(r4, 9);
  GTE_MFC2(r5, 10);
  this->m[2][0] = r4;
  this->m[2][1] = r5;
  MFLO(p);
  this->m[2][2] = p >> 12;
}

/* The rotation matrix from a vector of three angles, the products in the
 * other order of axes from Matrix::RotationXYZ's. */
void Matrix::RotationYXZ(SVector *r) {
  int r4;
  int r5;
  short (*t)[2] = rcossin_tbl;
  short *e;
  int sx, cx, sy, cy, sz, cz;
  int x, y;
  int v, w;
  u32 p;

  x = r->vx;
  y = r->vy;
  e = t[x & 0xFFF];
  cx = e[1];
  sx = e[0];
  e = t[y & 0xFFF];
  cy = e[1];
  sy = e[0];
  x = r->vz;
  e = t[x & 0xFFF];
  cz = e[1];
  sz = e[0];
  MULT(sx, sy);
  GTE_MTC2(cx, 8);
  GTE_MTC2(sy, 9);
  GTE_MTC2(sz, 10);
  GTE_MTC2(cz, 11);
  gte_gpf12();
  this->m[1][2] = -sx;
  GTE_MFC2(r4, 9);
  GTE_MFC2(r5, 10);
  GTE_MFC2(w, 11);
  MFLO(p);
  v = p >> 12;
  GTE_MTC2(cz, 9);
  MULT(cy, sx);
  GTE_MTC2(-sz, 10);
  GTE_MTC2(cy, 11);
  GTE_CTC2(sz, 0);
  GTE_CTC2(cz, 2);
  GTE_CTC2(v, 4);
  gte_op12();
  this->m[0][2] = r4;
  this->m[1][0] = r5;
  this->m[1][1] = w;
  GTE_MFC2(r4, 9);
  GTE_MFC2(r5, 10);
  MFLO(p);
  v = p >> 12;
  GTE_MTC2(v, 9);
  MULT(cx, cy);
  GTE_MTC2(sy, 10);
  GTE_MTC2(sz, 11);
  GTE_CTC2(-sy, 0);
  GTE_CTC2(v, 2);
  GTE_CTC2(cz, 4);
  gte_op12();
  this->m[0][0] = r4;
  this->m[0][1] = r5;
  GTE_MFC2(r4, 9);
  GTE_MFC2(r5, 10);
  this->m[2][0] = r4;
  this->m[2][1] = r5;
  MFLO(p);
  this->m[2][2] = p >> 12;
}

/* d = s's transpose, its translation copied. */
void Matrix::Transpose(Matrix *s) {
  short a;
  short b;
  short c;
  int x;
  int y;
  int z;

  a = s->m[0][0];
  b = s->m[1][0];
  c = s->m[2][0];
  this->m[0][0] = a;
  this->m[0][1] = b;
  this->m[0][2] = c;
  a = s->m[0][1];
  b = s->m[1][1];
  c = s->m[2][1];
  this->m[1][0] = a;
  this->m[1][1] = b;
  this->m[1][2] = c;
  a = s->m[0][2];
  b = s->m[1][2];
  c = s->m[2][2];
  this->m[2][0] = a;
  this->m[2][1] = b;
  this->m[2][2] = c;
  x = s->t[0];
  y = s->t[1];
  z = s->t[2];
  this->t[0] = x;
  this->t[1] = y;
  this->t[2] = z;
}

/* m inverted in place: transposed, its translation through it and negated. */
void Matrix::Invert() {
  Vector3 v;
  short t;

  t = this->m[0][1];
  this->m[0][1] = this->m[1][0];
  this->m[1][0] = t;
  t = this->m[0][2];
  this->m[0][2] = this->m[2][0];
  this->m[2][0] = t;
  t = this->m[1][2];
  this->m[1][2] = this->m[2][1];
  this->m[2][1] = t;
  this->Rotate((Vector3 *)this->t, &v);
  {
    int x = v.vx;
    int y = v.vy;
    int z = v.vz;

    x = -x;
    y = -y;
    z = -z;
    this->t[0] = x;
    this->t[1] = y;
    this->t[2] = z;
  }
}

/* d = s inverted. */
Matrix *Matrix::Inverse(Matrix *s) {
  Vector3 *t = (Vector3 *)this->t;
  short a;
  short b;
  short c;

  a = s->m[0][0];
  b = s->m[1][0];
  c = s->m[2][0];
  this->m[0][0] = a;
  this->m[0][1] = b;
  this->m[0][2] = c;
  a = s->m[0][1];
  b = s->m[1][1];
  c = s->m[2][1];
  this->m[1][0] = a;
  this->m[1][1] = b;
  this->m[1][2] = c;
  a = s->m[0][2];
  b = s->m[1][2];
  c = s->m[2][2];
  this->m[2][0] = a;
  this->m[2][1] = b;
  this->m[2][2] = c;
  this->Rotate((Vector3 *)s->t, t);
  t->Negate();
  return this;
}

/* A matrix looking along s's third column, y up (by value: its hidden
 * pointer is where a member's this would be). */
Matrix Matrix::LookAlong(Matrix *s) return m {
  Vector3 up;
  Vector3 fwd;

  up.Set(0, 0x1000, 0);
  fwd.vx = s->m[2][0];
  fwd.vy = s->m[2][1];
  fwd.vz = s->m[2][2];
  Vector3 side = up.Cross(fwd);
  side.Normalize();
  up.Set(fwd.Cross(side) >> 12);
  m.t[2] = 0;
  m.t[1] = 0;
  m.t[0] = 0;
  m.m[0][0] = side.vx;
  m.m[1][0] = side.vy;
  m.m[2][0] = side.vz;
  m.m[0][1] = up.vx;
  m.m[1][1] = up.vy;
  m.m[2][1] = up.vz;
  m.m[0][2] = fwd.vx;
  m.m[1][2] = fwd.vy;
  m.m[2][2] = fwd.vz;
}

/* A rotation about y from the matrix's direction (x and z of its third column),
 * its length approximated. */
Matrix Matrix::RotationY() return r {
  int x = this->m[0][2];
  int z = this->m[2][2];
  int ax = x < 0 ? -x : x;
  int az = z < 0 ? -z : z;
  int mx = az;

  if (az < ax) {
    mx = ax;
  }
  mx = 0x1000000 / ((ax + az + mx * 2) / 3);
  r.m[1][0] = 0;
  r.m[0][1] = 0;
  r.m[2][1] = 0;
  r.m[1][2] = 0;
  r.t[2] = 0;
  r.t[1] = 0;
  r.t[0] = 0;
  r.m[1][1] = 0x1000;
  x = x * mx >> 12;
  r.m[2][0] = -x;
  r.m[0][2] = x;
  z = z * mx >> 12;
  r.m[0][0] = z;
  r.m[2][2] = z;
}

/* The angles of a rotation matrix. */
SVector *Matrix::AnglesYXZ(SVector *r) {
  r->vx = 0x400 - gAcosTable[(0x1000 - this->m[1][2]) >> 1];
  r->vy = ratan2(this->m[0][2], this->m[2][2]);
  r->vz = ratan2(this->m[1][0], this->m[1][1]);
  return r;
}

/* The angles of a rotation matrix, as Rx Ry Rz (Matrix::AnglesYXZ' are Ry Rx
 * Rz): y from m[0][2] (its sine), x and z through its cosine. */
SVector *Matrix::AnglesXYZ(SVector *r) {
  int a = this->m[0][2];
  int c = MathSqrt(0x1000000 - a * a);
  int y;
  int x;

  if (c > 0) {
    int w;

    r->vy = ratan2(a, c);
    w = (this->m[2][2] << 12) / c;
    r->vx = ratan2(-(this->m[1][2] << 12) / c, w);
    x = (this->m[0][0] << 12) / c;
    y = -(this->m[0][1] << 12) / c;
  } else {
    r->vy = a >= 0 ? 0x400 : -0x400;
    r->vx = 0;
    x = this->m[1][1];
    y = this->m[1][0];
  }
  r->vz = ratan2(y, x);
  return r;
}

/* The GTE's rotation matrix times n, into out: n's columns through IR, V0 and
 * V1 in turn, the products' columns packed back into rows. Returns out. */
Matrix *Matrix::MulGte(Matrix *out) {
  int *s = (int *)this;
  int *d = (int *)out;
  int x, y, z, u, p, q;

  x = s[0];
  y = s[1];
  z = s[3];
  GTE_MTC2(x, 9);
  GTE_MTC2(y >> 16, 10);
  GTE_MTC2(z, 11);
  x = (u32)x >> 16;
  z = (u32)z >> 16;
  GTE_MVMVA_B(1, 0, 3, 3, 0);
  u = s[2];
  GTE_MTC2(z, 1);
  x |= u << 16;
  GTE_MTC2(x, 0);
  GTE_MFC2(x, 9);
  GTE_MFC2(z, 10);
  GTE_MFC2(p, 11);
  GTE_MVMVA_B(1, 0, 0, 3, 0);
  u = (y & 0xFFFF) | (u & 0xFFFF0000);
  GTE_MTC2(u, 2);
  GTE_LWC2(3, 16, s);
  GTE_MFC2(y, 9);
  GTE_MFC2(u, 10);
  GTE_MFC2(q, 11);
  GTE_MVMVA_B(1, 0, 1, 3, 0);
  d[0] = (x & 0xFFFF) | (y << 16);
  d[3] = (p & 0xFFFF) | (q << 16);
  GTE_MFC2(x, 9);
  GTE_MFC2(y, 10);
  d[1] = (x & 0xFFFF) | (z << 16);
  d[2] = (u & 0xFFFF) | (y << 16);
  GTE_SWC2(11, 16, d);
  return out;
}

/* m times n (m set as the GTE's rotation matrix): MulGte's steps, written
 * out. The matrix goes through $v1 and $a2 (GTE_SET_ROT_R picked $a3);
 * through an inline of MulGte's code, two of n's words swap $t0 and $t1. */
Matrix *Matrix::Mul(Matrix *n, Matrix *out) {
  int *s = (int *)n;
  int *d = (int *)out;
  int *e;
  int x, y, z, u, p, q;

  GTE_SET_ROT_VA2(this);
  x = s[0];
  y = s[1];
  z = s[3];
  GTE_MTC2(x, 9);
  GTE_MTC2(y >> 16, 10);
  GTE_MTC2(z, 11);
  x = (u32)x >> 16;
  z = (u32)z >> 16;
  GTE_MVMVA_B(1, 0, 3, 3, 0);
  u = s[2];
  GTE_MTC2(z, 1);
  x |= u << 16;
  GTE_MTC2(x, 0);
  GTE_MFC2(x, 9);
  GTE_MFC2(z, 10);
  GTE_MFC2(p, 11);
  GTE_MVMVA_B(1, 0, 0, 3, 0);
  u = (y & 0xFFFF) | (u & 0xFFFF0000);
  GTE_MTC2(u, 2);
  GTE_LWC2(3, 16, s);
  GTE_MFC2(y, 9);
  GTE_MFC2(u, 10);
  GTE_MFC2(q, 11);
  GTE_MVMVA_B(1, 0, 1, 3, 0);
  d[0] = (x & 0xFFFF) | (y << 16);
  d[3] = (p & 0xFFFF) | (q << 16);
  e = d;
  GTE_MFC2(x, 9);
  GTE_MFC2(y, 10);
  d[1] = (x & 0xFFFF) | (z << 16);
  d[2] = (u & 0xFFFF) | (y << 16);
  GTE_SWC2(11, 16, e);
  return out;
}

/* A vector through the rotation matrix at full precision: each component's
 * top bits (x >> 15, the sign kept apart) through IR unshifted, its low 15
 * bits through V0, then the two added. Returns out. */
inline Vector3 *Vector3::RotateGteInline(Vector3 *out) {
  int x = vx;
  int y = vy;
  int z = vz;
  int hx, hy, hz;

  if (x < 0) {
    x = -x;
    hx = -(x >> 15);
    x = -(x & 0x7FFF);
  } else {
    hx = x >> 15;
    x &= 0x7FFF;
  }
  if (y < 0) {
    y = -y;
    hy = -(y >> 15);
    y = -(y & 0x7FFF);
  } else {
    hy = y >> 15;
    y &= 0x7FFF;
  }
  if (z < 0) {
    z = -z;
    hz = -(z >> 15);
    z = -(z & 0x7FFF);
  } else {
    hz = z >> 15;
    z &= 0x7FFF;
  }
  GTE_MTC2(hx, 9);
  GTE_MTC2(hy, 10);
  GTE_MTC2(hz, 11);
  GTE_MVMVA(0, 0, 3, 3, 0);
  GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
  GTE_MTC2(z, 1);
  GTE_MFC2(hx, 25);
  GTE_MFC2(hy, 26);
  GTE_MFC2(hz, 27);
  GTE_MVMVA_B(1, 0, 0, 3, 0);
  hx <<= 3;
  hy <<= 3;
  hz <<= 3;
  GTE_MFC2(x, 25);
  GTE_MFC2(y, 26);
  GTE_MFC2(z, 27);
  x += hx;
  y += hy;
  z += hz;
  out->vx = x;
  out->vy = y;
  out->vz = z;
  return out;
}

/* v through m's rotation (the GTE's rotation matrix set from it). */
Vector3 *Matrix::Rotate(Vector3 *v, Vector3 *out) {
  GTE_SET_ROT_R(this);
  return v->RotateGteInline(out);
}

/* v through the GTE's rotation matrix. */
Vector3 *Vector3::RotateGte(Vector3 *out) { return RotateGteInline(out); }
