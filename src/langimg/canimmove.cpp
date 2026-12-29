#include "common.h"
#include "gte.h"
#include "langimg/canim.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/mesh.h"
#include "langimg/screen.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"
#include "stdarg.h"

/* The animations' second file (canim.cpp): CanimMove and CanimMoveCamera,
 * to CanimAngleNear and CanimMoveCamera's synthesized destructor, which GCC
 * writes at the end; its data is their vtables (CanimMoveCamera's first: the
 * class defined last). */

CanimMoveKey::CanimMoveKey() {
  m_bits.m_moves = 1;
  m_bits.m_turns = 1;
}

CanimMove::~CanimMove() {}

// Whether two angles differ
static inline int AngNe49(SVECTOR *a, SVECTOR *b) {
  int r = 0;

  if (a->vx != b->vx || a->vy != b->vy || a->vz != b->vz) {
    r = 1;
  }
  return r;
}

/* The step started: snapped to its key or its state kept, the base's start,
 * then whether the next key moves and turns it, and the curve's tangents for a
 * key of kind 1. */
void CanimMove::Start(int dflt, int dir, int e, int sub) {
  CanimMoveKey *k;

  if (m_key) {
    // A call in each branch (GCC merges their tails): one call through a chosen
    // offset and function put them in $v1 and $v0, not $a0 and $v1
    if (e) {
      ApplyKey();
    } else {
      KeepState();
    }
  }
  CanimBase::Start(dflt, dir, e, sub);
  k = (CanimMoveKey *)m_nextKey;
  if (k) {
    CanimMoveKey *p;
    Vector3 a, b;
    SVECTOR u, t;
    int f, g;

    t = *k->m_ang;
    p = (CanimMoveKey *)m_key;
    CanimAngleNear(&m_ang.vx, t.vx);
    CanimAngleNear(&m_ang.vy, t.vy);
    CanimAngleNear(&m_ang.vz, t.vz);
    m_lastAng = m_ang;
    a.Set(*p->m_pos);
    b.Set(*k->m_pos);
    f = 0;
    if (e || m_lastPos != b) {
      f = 1;
    }
    k->m_bits.m_moves = f;
    if (!m_path.m_facePath) {
      u = *p->m_ang;
      t = *k->m_ang;
    }
    g = 0;
    if (e || m_path.m_facePath || AngNe49(&m_lastAng, &t)) {
      g = 1;
    }
    k->m_bits.m_turns = g;
    if (k->m_bits.m_kind == 1) {
      Tangents();
      if (!m_path.m_facePath) {
        AngleTangents();
      }
    }
  }
}

// The position copied out with its first word read through the object and the
// other two through the pointer to it. The original's GCSE knew the pointer
// (pinned to $s2 here, so GCSE no longer tracks it) was &o->m_pos at every
// later copy, and folded only the word at offset 0 into 0x44($s0).
static inline void VecCopyO49(Vector3 *d, CanimMove *o, Vector3 *s) {
  int x = o->m_pos.vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// The same into a matrix's translation.
static inline void SetTransO49(Matrix *m, CanimMove *o, Vector3 *v) {
  int x = o->m_pos.vx;
  int y = v->vy;
  int z = v->vz;

  m->t[0] = x;
  m->t[1] = y;
  m->t[2] = z;
}

/* The object moved along its keys: to the next key's position and angles at
 * once (or with no time), or eased towards them (along a curve for a key of
 * kind 1); then what it drives at gCobjetAnimated given its matrix, or its
 * angles and position. 1 if it moved. */
int CanimMove::Update() {
  int r = 0;
  // &o->m_pos, pinned to the original's $s2: as a pseudo it outranks the object
  // for $s0
  register Vector3 *q asm("$18");
  Matrix m;
  Vector3 was, now;
  Vector3 p0, p1;
  SVECTOR a0, a1;
  Vector3 pos;
  SVECTOR ang;
  int unused[10] UNUSED; // the frame's 0x28 bytes above the locals

  if (CanimBase::Update()) {
    CanimMoveKey *a;
    CanimMoveKey *b;

    m_path.m_bits.m_matSet = 0;
    m_path.m_bits.m_moved = 0;
    m_turnBits.m_turned = 0;
    a = (CanimMoveKey *)m_nextKey;
    b = (CanimMoveKey *)m_endKey;
    // With no keys, straight out: the original's branch goes to the exit (r in
    // its delay slot), past the r && gCobjetAnimated test (CSE threaded it with
    // r known to be 0)
    if (!a && !b) {
      goto out;
    }
    {
      CanimMoveKey *n = (CanimMoveKey *)m_key;
      CanimMoveKey *k = a;
      int alone = 0;

      if (!k) {
        alone = 1;
        k = b;
      }
      p0.Set(*n->m_pos);
      p1.Set(*k->m_pos);
      if (!m_path.m_facePath) {
        a0 = *n->m_ang;
        a1 = *k->m_ang;
      }
      if (m_duration <= 0 || alone) {
        m_path.m_bits.m_moved = 1;
        q = &m_pos;
        q->Set(p1);
        m_turnBits.m_turned = 1;
        m_ang = a1;
        r = 1;
      } else {
        if ((u32)m_progress > 0x10000) {
          m_progress = 0x10000;
        }
        q = &m_pos;
        was.Set(*q);
        r = 1;
        // The copy the original reads the new position through ($s1, set in the
        // curve test's delay slot)
        Vector3 *w = q;
        {
          int curve = k->m_bits.m_kind == 1;

          if (curve) {
            Curve(&p0, &p1, &a0, &a1, k);
          } else {
            Line(&p1, &a1);
          }
        }
        VecCopyO49(&now, this, w);
        if (m_path.m_facePath) {
          FacePath(&m, &was, &now);
        }
      }
    }
    if (r && gCobjetAnimated) {
      int mat = m_path.m_bits.m_matSet;

      if (mat) {
        gCobjetAnimated->m_flags |= 0x200;
        SetTransO49(&m, this, q);
        *gCobjetAnimated->m_matp = m;
      } else if (gCobjetAnimated->m_matp) {
        VecCopyO49(&pos, this, q);
        ang = m_ang;
        CobjetAnglesCache(gCobjetAnimated, &ang);
        if (gCobjetAnimated->m_flags & 0x8000) {
          gCobjetAnimated->SetRotationXZY(&ang, &pos);
        } else {
          gCobjetAnimated->SetRotationXYZ(&ang, &pos);
        }
        // The moved flag in a local: the original extracts it (sll, sra) where
        // the test alone folds into an andi
        int ps = m_path.m_bits.m_moved;

        // The angles' 24 bits tested shifted to the top (sll 8, as the
        // original): the bit-field's test (signed or not, or read into a local)
        // is an and with 0xFFFFFF
        if (ps || m_turnFlags << 8) {
          gCobjetAnimated->m_flags |= 0x200;
        }
      }
    }
  }
out:
  return r;
}

/* Was chunk_50 (docs/matching/issue-51-langimg-chunk50.md) */

static inline void Halve50(SVECTOR *v) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  v->vx = x >> 1;
  v->vy = y >> 1;
  v->vz = z >> 1;
}

CanimKey *CanimMove::NewKey() { return new CanimMoveKey; }

/* A matrix looking from a to b (or along the way it last moved). */
void CanimMove::FacePath(Matrix *out, Vector3 *a, Vector3 *b) {
  Vector3 z;
  Vector3 d;
  Vector3 *pz = &z;
  Vector3 *pd = &d;

  pz->vx = 0;
  pz->vy = 0;
  pz->vz = 0;
  VecSubTo(pd, b, a);
  if (*pd == *pz) {
    d.Set(m_dir);
  }
  if (!(*pd == *pz)) {
    Matrix m;

    MatLookAt(&m, pz, pd);
    *out = m;
    m_path.m_flags = (m_path.m_flags & ~0xF00) | 0x100;
  }
  m_dir.Set(d);
}

// The angles' helpers, written as chunk_68's SVecAdd (each component read into
// an int first)
static inline int SVecNe50(SVECTOR *a, SVECTOR *b) {
  return a->vx != b->vx || a->vy != b->vy || a->vz != b->vz;
}
static inline SVECTOR *SVecSub50(SVECTOR *v, SVECTOR *a) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  x -= a->vx;
  y -= a->vy;
  z -= a->vz;
  v->vx = x;
  v->vy = y;
  v->vz = z;
  return v;
}
static inline SVECTOR *SVecAdd50(SVECTOR *v, SVECTOR *a) {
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
static inline SVECTOR *SVecAddTo50(SVECTOR *d, SVECTOR *a, SVECTOR *b) {
  int x = a->vx;
  int y = a->vy;
  int z = a->vz;

  x += b->vx;
  y += b->vy;
  z += b->vz;
  d->vx = x;
  d->vy = y;
  d->vz = z;
  return d;
}
/* Its position m_progress of the way from the step's start to v, and the same
 * for its angles to a (m_path.m_flags and m_turnFlags marked). */
void CanimMove::Line(Vector3 *v, SVECTOR *a) {
  if (*v != m_lastPos) {
    Vector3 d;
    Vector3 p;
    Vector3 q;

    d = m_lastPos;
    *v -= d;
    {
      int k = m_progress;

      p.vx = MULSHIFT(k, v->vx, 16);
      p.vy = MULSHIFT(k, v->vy, 16);
      p.vz = MULSHIFT(k, v->vz, 16);
    }
    VecAddTo(&q, &m_lastPos, &p);
    m_pos.Set(q);
    *v += d;
    m_path.m_flags = (m_path.m_flags & 0xFFFF0FFF) | 0x1000;
  }
  if (!m_path.m_facePath) {
    if (SVecNe50(a, &m_lastAng)) {
      SVECTOR t;
      SVECTOR r;
      SVECTOR u;

      t = m_lastAng;
      SVecSub50(a, &t);
      {
        int k = m_progress;
        short x, y, z;

        x = MULSHIFT(k, (int)a->vx, 16);
        r.vx = x;
        y = MULSHIFT(k, (int)a->vy, 16);
        r.vy = y;
        z = MULSHIFT(k, (int)a->vz, 16);
        r.vz = z;
      }
      SVecAddTo50(&u, &m_lastAng, &r);
      m_ang = u;
      SVecAdd50(a, &t);
      m_turnFlags = (m_turnFlags & 0xFF000000) | 1;
    }
  }
}

/* The curve's tangents at the step's two ends: half the differences of the keys
 * around them. */
void CanimMove::Tangents() {
  CanimMoveKey *a = (CanimMoveKey *)m_key;
  CanimMoveKey *b = (CanimMoveKey *)m_nextKey;
  CanimMoveKey *c = (CanimMoveKey *)b->m_next;
  Vector3 p0;
  Vector3 p1;
  Vector3 p2;
  Vector3 p3;
  Vector3 t;

  p0.Set(*(((CanimMoveKey *)a->m_prev)->m_pos));
  p1.Set(*a->m_pos);
  p2.Set(*b->m_pos);
  p3.Set(*c->m_pos);
  VecSubTo(&t, &p2, &p0);
  m_tan0.Set(t);
  VecSubTo(&t, &p3, &p1);
  m_tan1.Set(t);
  m_tan0 >>= 1;
  m_tan1 >>= 1;
}

/* The same for its angles (the differences in ints, read into them first, so
 * the halves are read as signed). */
void CanimMove::AngleTangents() {
  CanimMoveKey *p = (CanimMoveKey *)m_key;
  CanimMoveKey *q = (CanimMoveKey *)m_nextKey;
  CanimMoveKey *pp = (CanimMoveKey *)p->m_prev;
  CanimMoveKey *qn = (CanimMoveKey *)q->m_next;
  SVECTOR a, b, c, d, t;

  a = *pp->m_ang;
  b = *p->m_ang;
  c = *q->m_ang;
  d = *qn->m_ang;
  {
    int x1 = c.vx;
    int y1 = c.vy;
    int z1 = c.vz;
    int x2 = d.vx;
    int y2 = d.vy;
    int z2 = d.vz;

    x1 -= a.vx;
    y1 -= a.vy;
    z1 -= a.vz;
    x2 -= b.vx;
    y2 -= b.vy;
    z2 -= b.vz;
    t.vx = x1;
    t.vy = y1;
    t.vz = z1;
    m_angTan0 = t;
    t.vx = x2;
    t.vy = y2;
    t.vz = z2;
    m_angTan1 = t;
  }
  Halve50(&m_angTan0);
  Halve50(&m_angTan1);
}

/* Its position and angles on the curve from p0 to p1 (and a0 to a1), m_progress
 * of the way along: the cubic Hermite blend of the ends and the directions at
 * them (27-bit fractions). */
void CanimMove::Curve(Vector3 *p0, Vector3 *p1, SVECTOR *a0, SVECTOR *a1,
                      CanimMoveKey *k) {
  CanimMoveKey *na = (CanimMoveKey *)m_key->m_prev;
  CanimMoveKey *nb;
  Vector3 pa;
  Vector3 pb;
  SVECTOR sa;
  SVECTOR sb;
  int h00, h01, h10, h11;

  pa.Set(*na->m_pos);
  nb = (CanimMoveKey *)k->m_next;
  {
    // Read into ints, not a struct copy: the copy's temporaries took saved
    // registers.
    Vector3 *s = nb->m_pos;
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;
    pb.vx = x;
    pb.vy = y;
    pb.vz = z;
  }
  sa = *na->m_ang;
  sb = *nb->m_ang;
  {
    int u = m_progress << 11;
    int tt = MULSHIFT(m_progress, m_progress, 2);
    int ttt = MULSHIFT(m_progress, tt, 19);

    tt >>= 3;
    h00 = ttt * 2 - tt * 3 + 0x8000000;
    h01 = tt * 3 - ttt * 2;
    h10 = ttt - tt * 2 + u;
    h11 = ttt - tt;
  }
  {
    Vector3 r;
    Vector3 a, b, c, d;
    Vector3 s3, s2, s1;

    a.vx = MULSHIFT(p0->vx, h00, 27);
    a.vy = MULSHIFT(p0->vy, h00, 27);
    a.vz = MULSHIFT(p0->vz, h00, 27);
    b.vx = MULSHIFT(p1->vx, h01, 27);
    b.vy = MULSHIFT(p1->vy, h01, 27);
    b.vz = MULSHIFT(p1->vz, h01, 27);
    c.vx = MULSHIFT(m_tan0.vx, h10, 27);
    c.vy = MULSHIFT(m_tan0.vy, h10, 27);
    c.vz = MULSHIFT(m_tan0.vz, h10, 27);
    d.vx = MULSHIFT(m_tan1.vx, h11, 27);
    d.vy = MULSHIFT(m_tan1.vy, h11, 27);
    d.vz = MULSHIFT(m_tan1.vz, h11, 27);
    // The sums' addresses in locals (p2 before the first call, in $s0; p1 and
    // p3 spilled), and r copied as ints after them, so the position's copy
    // reuses its loads.
    Vector3 *p1 = &s1;
    Vector3 *p3 = &s3;
    Vector3 *p2 = &s2;
    VecAddTo(p1, &a, &b);
    VecAddTo(p2, p1, &c);
    VecAddTo(p3, p2, &d);
    r.Set(s3);
    m_pos.Set(s3);
  }
  m_path.m_flags = (m_path.m_flags & 0xFFFF0FFF) | 0x1000;
  if (!m_path.m_facePath) {
    SVECTOR r;
    SVECTOR a, b, c, d;
    SVECTOR s3, s2, s1;

    a.vx = MULSHIFT((int)a0->vx, h00, 27);
    a.vy = MULSHIFT((int)a0->vy, h00, 27);
    a.vz = MULSHIFT((int)a0->vz, h00, 27);
    b.vx = MULSHIFT((int)a1->vx, h01, 27);
    b.vy = MULSHIFT((int)a1->vy, h01, 27);
    b.vz = MULSHIFT((int)a1->vz, h01, 27);
    c.vx = MULSHIFT((int)m_angTan0.vx, h10, 27);
    c.vy = MULSHIFT((int)m_angTan0.vy, h10, 27);
    c.vz = MULSHIFT((int)m_angTan0.vz, h10, 27);
    d.vx = MULSHIFT((int)m_angTan1.vx, h11, 27);
    d.vy = MULSHIFT((int)m_angTan1.vy, h11, 27);
    d.vz = MULSHIFT((int)m_angTan1.vz, h11, 27);
    SVecAddTo50(&s1, &a, &b);
    SVecAddTo50(&s2, &s1, &c);
    SVecAddTo50(&s3, &s2, &d);
    r = s3;
    m_ang = r;
    m_turnFlags = (m_turnFlags & 0xFF000000) | 1;
  }
}

/* At its key at once: its position and angles, then kept as the step's start.
 */
void CanimMove::ApplyKey() {
  CanimMoveKey *src = (CanimMoveKey *)m_key;

  if (src) {
    m_pos.Set(*src->m_pos);
    m_ang = *src->m_ang;
    KeepState();
  }
}

/* The current position and angles kept as the step's start. */
void CanimMove::KeepState() {
  m_lastPos.Set(m_pos);
  m_lastAng = m_ang;
}

/* The camera's move: no target. */
CanimMoveCamera::CanimMoveCamera() {
  m_id = 4;
  m_target = -1;
}

/* Its target given to the camera it drives (an object with flag 0x8000), then
 * moved. */
int CanimMoveCamera::Update() {
  CobjetCameraMotion *p = (CobjetCameraMotion *)gCobjetAnimated;

  if (p->m_flags & 0x8000) {
    p->m_target = m_target;
  }
  return CanimMove::Update();
}

/* An angle brought within half a turn of b (in 4096ths). */
void CanimAngleNear(short *a, short b) {
  // The loop through a copy of the pointer keeps the angle in $a2 and the test
  // after it reads that register; the limit in a variable gives its addiu and
  // slt (with a alone GCC reloads the angle after the loop, and compares with
  // slti)
  int h = 0x800;
  short *p = a;

  while (b < *p) {
    *p -= 0x1000;
  }
  if (h < b - *a) {
    *a += 0x1000;
  }
}
