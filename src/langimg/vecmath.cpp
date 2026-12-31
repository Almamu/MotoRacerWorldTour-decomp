#include "langimg/vecmath.h"
#include "common.h"
#include "langimg/camera.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/loading.h"
#include "langimg/script.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgte.h>

/* The script's evaluator, the math, matrices and vectors: the old chunk_67
 * (transposes, inverses, angles, minima;
 * docs/matching/issue-68-langimg-chunk67.md) and chunk_68's head, the vectors'
 * operators to SVecSubTo (docs/matching/issue-69-langimg-chunk68.md). */

extern int gRandSeeds[]; // the random numbers' seeds, by slot
extern u16 gAcosTable[]; // an arc cosine table
void GameInitHook(void);

int Script::Eval() {
  int vals[256];
  int n = 0;
  ScriptOp ents[256];
  int i;
  int v;
  u16 t;
  int k;

  for (i = 0; i < m_opCount; i++) {
    if (m_ops[i].m_op != ScriptOp::OP_PUSH &&
        m_ops[i].m_op != ScriptOp::OP_ASSIGN) {
      if (ents[n - 1].m_kind == ScriptOp::KIND_VARIABLE) {
        ScriptSlot *sl = m_vars->SlotOf(ents[n - 1].m_address);

        if (sl && !sl->m_set) {
          goto unset;
        }
      }
      if (m_ops[i].m_op != ScriptOp::OP_NEGATE &&
          m_ops[i].m_op != ScriptOp::OP_NOT &&
          ents[n - 2].m_kind == ScriptOp::KIND_VARIABLE) {
        ScriptSlot *sl = m_vars->SlotOf(ents[n - 2].m_address);

        if (sl && !sl->m_set) {
          goto unset;
        }
      }
    }
    switch (m_ops[i].m_op) {
    case ScriptOp::OP_PUSH:
      switch (m_ops[i].m_kind) {
      case ScriptOp::KIND_VARIABLE:
        v = *m_ops[i].m_address;
        break;
      case ScriptOp::KIND_POINTER:
      case ScriptOp::KIND_CONSTANT:
        v = m_ops[i].m_value;
        break;
      }
      vals[n] = v;
      ents[n] = m_ops[i];
      n++;
      break;
    case ScriptOp::OP_DEREF:
      vals[n - 1] = *(int *)vals[n - 1];
      break;
    case ScriptOp::OP_CALL:
      if (m_ops[i].m_kind == ScriptOp::KIND_FUNCTION) {
        ScriptFn *f = m_ops[i].m_fn;
        // &vals[n] as an integer sum: the original adds the offset to the
        // array's address in this order (&vals[n] differs; workaround)
        int r = f->m_fn(f->m_ctx, (int *)((n << 2) + (int)vals), f->m_argc);
        int k;

        vals[n - m_ops[i].m_fn->m_argc] = r;
        k = n + 1;
        n = k - m_ops[i].m_fn->m_argc;
      }
      break;
    case ScriptOp::OP_ASSIGN:
      k = ents[0].m_kind;
      if (k == ScriptOp::KIND_POINTER) {
        ents[0].m_value = vals[n - 2];
      }
      t = k;
      if (t == ScriptOp::KIND_VARIABLE) {
        goto set;
      }
      if (t == ScriptOp::KIND_POINTER) {
      set:
        int x = vals[n - 1];
        ScriptSlot *sl;

        ents[0].m_op = ScriptOp::OP_PUSH;
        switch (ents[0].m_kind) {
        case ScriptOp::KIND_VARIABLE:
        case ScriptOp::KIND_POINTER:
          *ents[0].m_address = x;
          break;
        case ScriptOp::KIND_CONSTANT:
          ents[0].m_value = x;
          break;
        }
        sl = m_vars->SlotOf(ents[0].m_address);
        if (sl) {
          sl->m_set = 1;
        }
        return *ents[0].m_address;
      }
      m_error = ERROR_BAD_ASSIGN;
      return 0;
    case ScriptOp::OP_ADD:
      vals[n - 2] = vals[n - 2] + vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_SUB:
      vals[n - 2] = vals[n - 2] - vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_MUL:
      vals[n - 2] = vals[n - 2] * vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_DIV:
      if (!vals[n - 1]) {
        vals[n - 2] = 0;
      } else {
        vals[n - 2] = vals[n - 2] / vals[n - 1];
      }
      n--;
      break;
    case ScriptOp::OP_MOD:
      vals[n - 2] = vals[n - 2] % vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_EQUAL:
      vals[n - 2] = vals[n - 2] == vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_NOT_EQUAL:
      vals[n - 2] = vals[n - 2] != vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_AND:
      vals[n - 2] = vals[n - 2] && vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_OR:
      vals[n - 2] = vals[n - 2] || vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_NOT:
      if (vals[n - 1]) {
        vals[n - 1] = 0;
      } else {
        vals[n - 1] = 1;
      }
      break;
    case ScriptOp::OP_NEGATE:
      vals[n - 1] = -vals[n - 1];
      break;
    case ScriptOp::OP_LESS:
      vals[n - 2] = vals[n - 2] < vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_GREATER:
      vals[n - 2] = vals[n - 2] > vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_LESS_EQ:
      vals[n - 2] = vals[n - 2] <= vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_GREATER_EQ:
      vals[n - 2] = vals[n - 2] >= vals[n - 1];
      n--;
      break;
    }
  }
  return vals[0];
unset:
  m_error = ERROR_UNSET;
  return 0;
}

void GameInitHook(void) {}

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
  GTE_GPF(1);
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
  GTE_OP(1);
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
  GTE_OP(1);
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
void Matrix::RotationYXZ(SVECTOR *r) {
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
  GTE_GPF(1);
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
  GTE_OP(1);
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
  GTE_OP(1);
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

// d = -s, all three loads first
static inline void VecNeg(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = -x;
  d->vy = -y;
  d->vz = -z;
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
  VecNeg(t, t);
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
SVECTOR *Matrix::AnglesYXZ(SVECTOR *r) {
  r->vx = 0x400 - gAcosTable[(0x1000 - this->m[1][2]) >> 1];
  r->vy = ratan2(this->m[0][2], this->m[2][2]);
  r->vz = ratan2(this->m[1][0], this->m[1][1]);
  return r;
}

/* The angles of a rotation matrix, as Rx Ry Rz (Matrix::AnglesYXZ' are Ry Rx
 * Rz): y from m[0][2] (its sine), x and z through its cosine. */
SVECTOR *Matrix::AnglesXYZ(SVECTOR *r) {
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
static inline Matrix *GteMulMatrix(Matrix *n, Matrix *out) {
  int *s = (int *)n;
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

/* The GTE's rotation matrix times n. */
Matrix *Matrix::MulGte(Matrix *out) { return GteMulMatrix(this, out); }

/* m times n (m set as the GTE's rotation matrix): GteMulMatrix's steps, written
 * out. The matrix goes through $v1 and $a2 (GTE_SET_ROT_R picked $a3);
 * through GteMulMatrix, two of n's words swap $t0 and $t1. */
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
static inline Vector3 *GteRotateFull(Vector3 *v, Vector3 *out) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;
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
  return GteRotateFull(v, out);
}

/* v through the GTE's rotation matrix. */
Vector3 *Vector3::RotateGte(Vector3 *out) { return GteRotateFull(this, out); }

/* The rotation by a about axis v (4.12): v times the sine of half a, the
 * cosine of half a in w. */
Quaternion *Quaternion::FromAxis(Vector3 *v, int a) {
  int sn = rcossin_tbl[(a >> 1) & 0xFFF][0];

  this->x = v->vx * sn >> 12;
  this->y = v->vy * sn >> 12;
  this->z = v->vz * sn >> 12;
  this->w = rcossin_tbl[(a >> 1) & 0xFFF][1];
  return this;
}

/* Vector v turned by quaternion q into o (o's old value used for its dot
 * product with q's axis), in 4.12. */
void Quaternion::Rotate(Vector3 *o, Vector3 *v) {
  int s = (this->w * this->w - this->x * this->x - this->y * this->y -
           this->z * this->z)
              << 4 >>
          16;
  int d = (this->x * o->vx + this->y * o->vy + this->z * o->vz) << 4 >> 16;

  o->vx = (s * v->vx + 2 * (this->x * d) +
           (((this->w * this->y) >> 11) * v->vz -
            ((this->w * this->z) >> 11) * v->vy)) >>
          12;
  o->vy = (s * v->vy + 2 * (this->y * d) +
           (((this->w * this->z) >> 11) * v->vx -
            ((this->w * this->x) >> 11) * v->vz)) >>
          12;
  o->vz = (s * v->vz + 2 * (this->z * d) +
           (((this->w * this->x) >> 11) * v->vy -
            ((this->w * this->y) >> 11) * v->vx)) >>
          12;
}

/* A rotation matrix from a quaternion. */
void Quaternion::ToMatrix(Matrix *m) {
  int yy = this->y * this->y;
  int zz = this->z * this->z;
  int xy = this->x * this->y;
  int wz = this->w * this->z;
  int xz = this->x * this->z;
  int wy = this->w * this->y;
  int xx = this->x * this->x;
  int yz = this->y * this->z;
  int wx = this->w * this->x;

  m->m[0][0] = 0x1000 - ((yy + zz) >> 11);
  m->m[0][1] = (xy - wz) >> 11;
  m->m[0][2] = (xz + wy) >> 11;
  m->m[1][0] = (xy + wz) >> 11;
  m->m[1][1] = 0x1000 - ((xx + zz) >> 11);
  m->m[1][2] = (yz - wx) >> 11;
  m->m[2][0] = (xz - wy) >> 11;
  m->m[2][1] = (yz + wx) >> 11;
  m->m[2][2] = 0x1000 - ((xx + yy) >> 11);
  m->t[0] = 0;
  m->t[1] = 0;
  m->t[2] = 0;
}

int Random::TimeSeed() { return gTimer.m_now.m_t + 0x12345678; }

// The slot's address in a variable, as Random::Next's: gRandSeeds[i] = v shifts
// after the address load
void Random::Seed(int i, int v) {
  int *p = &gRandSeeds[i];
  *p = v;
}

/* Slot i's next random number (Park and Miller's, by Schrage's method), 0 to
 * 0x7FFF. */
int Random::Next(int i) {
  int *p = &gRandSeeds[i];
  int s = *p;
  int hi;
  int lo;
  int r;

  if (!s) {
    s = *p = (i << 16) + i;
  }
  hi = (s >> 16) * 16807;
  lo = (s & 0xFFFF) * 16807;
  r = lo + ((hi & 0x7FFF) << 16) + (hi >> 15);
  *p = r;
  if (r < 0) {
    r += 0x80000001;
  }
  *p = r;
  if (r > 0x7FFF) {
    r &= 0x7FFF;
  }
  return r;
}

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

/* The table itself, this file's .data (0x800C8D98) */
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

SVECTOR *SVecAdd(SVECTOR *v, SVECTOR *a) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  x += a->vx;
  y += a->vy;
  z += a->vz;
  v->vx = x;
  v->vy = y;
  v->vz = z;
  return v;
}

SVECTOR operator+(const SVECTOR &a, const SVECTOR &b) return d {
  int x = a.vx;
  int y = a.vy;
  int z = a.vz;

  x += b.vx;
  y += b.vy;
  z += b.vz;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}

SVECTOR operator-(const SVECTOR &a, const SVECTOR &b) return d {
  int x = a.vx;
  int y = a.vy;
  int z = a.vz;

  x -= b.vx;
  y -= b.vy;
  z -= b.vz;
  d.vx = x;
  d.vy = y;
  d.vz = z;
}
