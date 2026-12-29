#include "langimg/canim.h"
#include "common.h"
#include "gte.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/mesh.h"
#include "langimg/screen.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"
#include "stdarg.h"

/* The scene's animations (canim.h): CanimBase and its keys, CanimMove,
 * CanimMoveCamera, CanimSide and CanimVertex. One original file
 * (docs/source_files.md): the old chunk_49b, chunk_50 and chunk_51's head, up
 * to PosFromVec_51, an inline's copy GCC wrote after everything else; its data
 * is the classes' vtables, its .sbss the clocks. Each part matches with
 * chunk_50's flags (-fmove-all-movables).
 * (docs/matching/issue-50-langimg-chunk49.md) */

// The clocks (canim.h; uninitialized: this file's .sbss, docs/data_map.md
// ".bss")
int gCanimStepNow, gCanimStepRun, gCanimStepGame, D_800CB87C;
int gCanimTimeNow, gCanimTimeRun, gCanimTimeGame;

CanimKey::CanimKey() {
  m_next = 0;
  m_prev = 0;
  m_last = 1;
  m_time[0] = -1;
  m_time[1] = -1;
}

CanimBase::CanimBase() {
  m_play = 1;
  m_order = 1;
  m_keys = 0;
  m_bits.m_dir = 1;
  m_duration = 0;
  m_startTime = 0;
  m_key = 0;
  m_nextKey = 0;
  m_lastTime = 0;
  m_progress = 0;
  m_endKey = 0;
  m_1C = 0;
  m_bits.m_hold = 0;
  m_bits.m_16 = 0;
  m_bits.m_clock = 0;
}

/* The destructor: the ring of keys and m_1C deleted (GCC writes the delete
 * flag's test). */
CanimBase::~CanimBase() {
  CanimKey *n;
  CanimKey *first;

  n = m_keys;
  first = n;
  if (n) {
    do {
      CanimKey *next = n->m_next;

      if (n) {
        delete n;
      }
      n = next;
    } while (n != first);
  }
  if (m_1C) {
    delete[] m_1C;
    m_1C = 0;
  }
  m_keys = 0;
}

void CanimClocksUpdate(void) {
  gCanimTimeNow = gTimerNow.m_t;
  gCanimTimeRun = gTimerRunTime;
  gCanimStepRun = gCanimStepNow = gTimerElapsed;
}

void CanimGameClockUpdate(void) {
  gCanimTimeGame = gTimerGameTime;
  gCanimStepGame = gTimerFrameMs;
}

CanimKey *CanimBase::NewKey() { return 0; }

void CanimBase::Start(int dflt, int dir, int e, int sub) {
  CanimKey *l;
  int v;

  m_startTime = (&gCanimTimeNow)[m_bits.m_clock];
  if (sub != -1) {
    m_startTime -= sub;
  }
  if (dir) {
    m_bits.m_dir = dir;
  }
  l = NextKey();
  m_nextKey = l;
  v = -1;
  if (l) {
    v = l->m_time[((u32)m_flags >> 3) & 1];
  }
  if (v >= 0) {
    m_duration = v;
  } else {
    m_duration = dflt;
  }
  m_bits.m_snap = e;
}

/* The current key set n keys in from the start (or, going backwards, from
 * the end of the first run of keys), then stepped while the time *t covers
 * each key's time. */
void CanimBase::Seek(int dir, int *t, int n) {
  if (dir) {
    m_bits.m_dir = dir;
  }
  if (m_bits.m_dir >= 0) {
    CanimKey *p = m_keys;

    int k = n;

    if (p && k > 0) {
      do {
        p = p->m_next;
      } while (--k);
    }
    m_key = p;
  } else {
    CanimKey *h = m_keys;
    CanimKey *p = h;
    int c = 0;

    if (h && !h->m_last) {
      do {
        p = p->m_next;
        c++;
      } while (!p->m_last);
    }
    c++;
    if (c > 0) {
      int m = n + 1;
      int k = c - m;
      CanimKey *r;

      r = h;
      if (r && k > 0) {
        do {
          r = r->m_next;
        } while (--k);
      }
      m_key = r;
    }
  }
  if (t) {
    int go = 1;

    while (go) {
      CanimKey *x;
      int d;

      if (*t <= 0) {
        break;
      }
      x = NextKey();
      d = x->m_time[((u32)m_flags >> 3) & 1];
      if (d >= 0 && d < *t) {
        *t -= d;
        m_key = x;
      } else {
        go = 0;
      }
    }
  }
}

/* The key |direction| steps along, the direction chosen first by the order. */
CanimKey *CanimBase::NextKey() {
  int w = m_flags; // the flags word, kept for the flip
  int n = abs(m_bits.m_dir);
  int mode = m_order;
  CanimKey *r;
  r = 0;

  switch (mode) {
  case 1:
    break;
  case 2: {
    CanimKey *c = m_key;

    if ((c->m_last && m_bits.m_dir > 0) ||
        (c->m_prev->m_last && m_bits.m_dir < 0)) {
      // the direction flipped in the word read first: as a bit-field store, GCC
      // copies the word into another register in both branches to it
      m_flags = (w & ~0xF) | (-m_bits.m_dir & 0xF);
    }
    break;
  }
  case 3:
    n = Rand(5) & 0xF;
    m_bits.m_dir = (Rand(5) & 2) - 1;
    break;
  }
  if (n) {
    r = m_key;
    if (m_bits.m_dir > 0) {
      CanimKey *l = r;
      do {
        r = l->m_next;
      } while (--n);
    } else if (m_bits.m_dir < 0) {
      CanimKey *l = r;
      do {
        r = l->m_prev;
      } while (--n);
    }
  }
  return r;
}

/* CobjetLink's destructor: its list walked (its elements' destructors are
 * empty). */
CobjetLink::~CobjetLink() {
  CobjetLink *p = this;

  if (p) {
    do {
      p = p->m_next;
    } while (p);
  }
}

/* An animation stepped along its keys by its clock: when the step's time is
 * over, on to the next key (snapped to the run's start at its end, in order 1),
 * started again through its vtable, the progress in 16.16; again while it's
 * past the end. 1 while it runs. */
/* The 1 compared with m_order is a user variable set before the test of f
 * (loop.c then leaves it in the loop, set again in the test's delay slot), the
 * duration is in t (read again after the calls, its one register the
 * division's), and the direction is read in the test at each use (as a local it
 * took a copy and other registers). */
int CanimBase::Update() {
  int now = (&gCanimTimeNow)[m_bits.m_clock];
  int called = 0;
  int again;
  int r;

  do {
    r = 0;
    again = 0;
    m_endKey = 0;
    if (m_key && m_nextKey) {
      CanimKey *n = m_nextKey;
      int f = 0;
      int el;
      int t;

      if ((m_bits.m_dir > 0 && n->m_last) ||
          (m_bits.m_dir < 0 && n->m_prev->m_last)) {
        f = 1;
      }
      el = now - m_startTime;
      t = m_duration;
      if (el >= t || t <= 0) {
        int rest = el - t;
        int one;

        m_key = m_nextKey;
        one = 1;
        if (f && m_order == one) {
          Seek(0, &rest, 0);
          ApplyKey();
        }
        if (m_play == 2 || (m_play == 1 && !f)) {
          Start(m_duration, 0, called, rest);
        } else {
          m_endKey = m_nextKey;
          m_nextKey = 0;
        }
        t = m_duration;
        if (t <= 0) {
          goto done;
        }
      }
      m_progress = ((now - m_startTime) << 16) / t;
    done:
      m_lastTime = now;
      r = m_nextKey || m_endKey;
      if (m_progress > 0x10000) {
        if (m_nextKey) {
          again = 1;
        } else if (m_endKey) {
          again = 0;
          m_progress = 0x10000;
        }
      }
    }
    called = 1;
  } while (again);
  return r;
}

void CanimBase::KeepState() {}

void CanimBase::ApplyKey() {}

CanimMoveKey::CanimMoveKey() {
  m_bits.m_moves = 1;
  m_bits.m_turns = 1;
}

CanimMove::~CanimMove() {}

static inline void VecCopyL49(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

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
    VecCopyL49(&a, p->m_pos);
    VecCopyL49(&b, k->m_pos);
    f = 0;
    if (e || VecNotEqual(&m_lastPos, &b)) {
      f = 1;
    }
    k->m_bits.m_moves = f;
    if (!m_facePath) {
      u = *p->m_ang;
      t = *k->m_ang;
    }
    g = 0;
    if (e || m_facePath || AngNe49(&m_lastAng, &t)) {
      g = 1;
    }
    k->m_bits.m_turns = g;
    if (k->m_bits.m_kind == 1) {
      Tangents();
      if (!m_facePath) {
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
static inline void SetTransO49(MATRIX *m, CanimMove *o, Vector3 *v) {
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
  MATRIX m;
  Vector3 was, now;
  Vector3 p0, p1;
  SVECTOR a0, a1;
  Vector3 pos;
  SVECTOR ang;
  int unused[10] UNUSED; // the frame's 0x28 bytes above the locals

  if (CanimBase::Update()) {
    CanimMoveKey *a;
    CanimMoveKey *b;

    m_moveBits.m_matSet = 0;
    m_moveBits.m_moved = 0;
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
      VecCopyL49(&p0, n->m_pos);
      VecCopyL49(&p1, k->m_pos);
      if (!m_facePath) {
        a0 = *n->m_ang;
        a1 = *k->m_ang;
      }
      if (m_duration <= 0 || alone) {
        m_moveBits.m_moved = 1;
        q = &m_pos;
        VecCopyL49(q, &p1);
        m_turnBits.m_turned = 1;
        m_ang = a1;
        r = 1;
      } else {
        if ((u32)m_progress > 0x10000) {
          m_progress = 0x10000;
        }
        q = &m_pos;
        VecCopyL49(&was, q);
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
        if (m_facePath) {
          FacePath(&m, &was, &now);
        }
      }
    }
    if (r && gCobjetAnimated) {
      int mat = m_moveBits.m_matSet;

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
        int ps = m_moveBits.m_moved;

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

// A model's faces (gModels' item, mesh.h's Model), which CanimSide sets
#define PRIMS50(m) ((MeshFace *)((Model *)(m))->m_mesh->m_faces)

static inline void Halve50(SVECTOR *v) {
  int x = v->vx;
  int y = v->vy;
  int z = v->vz;

  v->vx = x >> 1;
  v->vy = y >> 1;
  v->vz = z >> 1;
}

static inline void VecCopyL50(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

CanimKey *CanimMove::NewKey() { return new CanimMoveKey; }

/* A matrix looking from a to b (or along the way it last moved). */
void CanimMove::FacePath(MATRIX *out, Vector3 *a, Vector3 *b) {
  Vector3 z;
  Vector3 d;
  Vector3 *pz = &z;
  Vector3 *pd = &d;

  pz->vx = 0;
  pz->vy = 0;
  pz->vz = 0;
  VecSubTo(pd, b, a);
  if (VecEqual(pd, pz)) {
    VecCopyL50(&d, &m_dir);
  }
  if (!VecEqual(pd, pz)) {
    MATRIX m;

    MatLookAt(&m, pz, pd);
    *out = m;
    m_moveFlags = (m_moveFlags & ~0xF00) | 0x100;
  }
  VecCopyL50(&m_dir, &d);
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
 * for its angles to a (m_moveFlags and m_turnFlags marked). */
void CanimMove::Line(Vector3 *v, SVECTOR *a) {
  if (VecNotEqual(v, &m_lastPos)) {
    Vector3 d;
    Vector3 p;
    Vector3 q;

    d = m_lastPos;
    VecSub(v, &d);
    {
      int k = m_progress;

      p.vx = MULSHIFT(k, v->vx, 16);
      p.vy = MULSHIFT(k, v->vy, 16);
      p.vz = MULSHIFT(k, v->vz, 16);
    }
    VecAddTo(&q, &m_lastPos, &p);
    VecCopyL50(&m_pos, &q);
    VecAdd(v, &d);
    m_moveFlags = (m_moveFlags & 0xFFFF0FFF) | 0x1000;
  }
  if (!m_facePath) {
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

  VecCopyL50(&p0, ((CanimMoveKey *)a->m_prev)->m_pos);
  VecCopyL50(&p1, a->m_pos);
  VecCopyL50(&p2, b->m_pos);
  VecCopyL50(&p3, c->m_pos);
  VecSubTo(&t, &p2, &p0);
  VecCopyL50(&m_tan0, &t);
  VecSubTo(&t, &p3, &p1);
  VecCopyL50(&m_tan1, &t);
  VecShr(&m_tan0, 1);
  VecShr(&m_tan1, 1);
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

  VecCopyL50(&pa, na->m_pos);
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
    VecCopyL50(&r, &s3);
    VecCopyL50(&m_pos, &s3);
  }
  m_moveFlags = (m_moveFlags & 0xFFFF0FFF) | 0x1000;
  if (!m_facePath) {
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
    VecCopyL50(&m_pos, src->m_pos);
    m_ang = *src->m_ang;
    KeepState();
  }
}

/* The current position and angles kept as the step's start. */
void CanimMove::KeepState() {
  VecCopyL50(&m_lastPos, &m_pos);
  m_lastAng = m_ang;
}

/* The constructor, a plain function: CanimBase's, CanimMove's inlined, then
 * its own. GCC's (CanimMoveCamera::CanimMoveCamera() { ... }) schedules the
 * second vtable's address before the return address's load; the vtables
 * declared as ints, whose addresses are taken, don't. */
extern int gCanimMoveVtable __asm__("_vt.9CanimMove");
extern int gCanimMoveCameraVtable __asm__("_vt.15CanimMoveCamera");
CanimBase *CanimBaseCtor49(CanimBase *o) asm("__9CanimBase");

CanimMoveCamera *CanimMoveCameraInit(CanimMoveCamera *o) {
  CanimBaseCtor49(o);
  CANIM_VTABLE(o) = &gCanimMoveVtable;
  o->m_facePath = 0;
  CANIM_VTABLE(o) = &gCanimMoveCameraVtable;
  o->m_id = 4;
  o->m_target = -1;
  return o;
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

// CanimMove's destructor by its symbol, given the flags (a plain destructor)
void CanimMoveDtor49(CanimMove *o, int f) asm("_._9CanimMove");

void CanimMoveCameraDelete(CanimMoveCamera *o, int f) { CanimMoveDtor49(o, f); }

CanimSideKey::CanimSideKey() { m_polys = 0; }

CanimSide::CanimSide() {
  m_id = 1;
  m_model = -1;
  m_keys = 0;
  m_prims = 0;
}

CanimSide::~CanimSide() {
  if (m_prims) {
    delete[] m_prims;
    m_prims = 0;
  }
}

/* The step started: with a key, snapped to it, or its polygons' texture pages
 * and CLUTs set from the key's and their state kept; then the base's start. */
void CanimSide::Start(int a, int b, int c, int d) {
  if (m_key) {
    if (c) {
      ApplyKey();
    } else {
      int i = m_count - 1;
      CanimPoly *poly = &m_polys[i];
      int *idx = &m_prims[i];
      u32 *c0 = poly->m_rgb;
      MeshFace *prims = PRIMS50(gModels->m_items[m_model]);
      CanimPoly *src = &((CanimSideKey *)m_key)->m_polys[i];

      do {
        MeshFace *p = &prims[*idx];
        int k;

        p->m_tex.m_tpage = src->m_tpage;
        p->m_tex.m_clut = src->m_clut;
        FaceSetTexturePage((BackdropFace *)p);
        if ((p->m_flags & 0x20004) == 0x20000) {
          *c0 &= 0xFF000000;
          *c0 |= (u32)p->m_colours & 0xFFFFFF;
        }
        k = (p->m_flags & 0x18000000) >> 27;
        do {
          u8 *ca, *cb;

          if ((p->m_flags & 0x20004) == 0x20004) {
            ((u32 *)poly)[k + 2] &= 0xFF000000;
            ((u32 *)poly)[k + 2] |= p->m_colours[k] & 0xFFFFFF;
          }
          cb = &poly->m_u[k];
          ca = cb;
          cb += 4;
          switch (k) {
          case 0:
            *ca = p->m_tex.m_u0;
            *cb = p->m_tex.m_v0;
            break;
          case 1:
            *ca = p->m_tex.m_u1;
            *cb = p->m_tex.m_v1;
            break;
          case 2:
            *ca = p->m_tex.m_u2;
            *cb = p->m_tex.m_v2;
            break;
          case 3:
            *ca = p->m_tex.m_u3;
            *cb = p->m_tex.m_v3;
            break;
          }
        } while (--k >= 0);
        src--;
        c0 -= 9;
        poly--;
        idx--;
      } while (--i >= 0);
    }
  }
  CanimBase::Start(a, b, c, d);
}

void CanimSide::ApplyKey() {
  if (m_key) {
    int i = m_count - 1;
    CanimPoly *dst = &m_polys[i];
    CanimPoly *poly = &((CanimSideKey *)m_key)->m_polys[i];
    MeshFace *prims = PRIMS50(gModels->m_items[m_model]);
    int *idx = &m_prims[i];

    do {
      MeshFace *p;
      u32 f;
      int k;

      *dst = *poly;
      p = &prims[*idx];
      f = p->m_flags;
      if ((f & 0x20004) == 0x20000) {
        p->m_colours = (u32 *)((u32)p->m_colours & 0xFF000000);
        p->m_colours = (u32 *)((u32)p->m_colours | (poly->m_rgb[0] & 0xFFFFFF));
      }
      k = (f & 0x18000000) >> 27;
      do {
        u8 a, b;

        if ((p->m_flags & 0x20004) == 0x20004) {
          p->m_colours[k] &= 0xFF000000;
          p->m_colours[k] |= ((u32 *)poly)[k + 2] & 0xFFFFFF;
        }
        a = poly->m_u[k];
        b = poly->m_v[k];
        switch (k) {
        case 0:
          p->m_tex.m_u0 = a;
          p->m_tex.m_v0 = b;
          break;
        case 1:
          p->m_tex.m_u1 = a;
          p->m_tex.m_v1 = b;
          break;
        case 2:
          p->m_tex.m_u2 = a;
          p->m_tex.m_v2 = b;
          break;
        case 3:
          p->m_tex.m_u3 = a;
          p->m_tex.m_v3 = b;
          break;
        }
      } while (--k >= 0);
      dst--;
      poly--;
      idx--;
    } while (--i >= 0);
  }
}

/* Its polygons given its model's primitives' colours and UVs
 * (CanimSide::SetPrims the other way round): the step's start kept. */
void CanimSide::KeepState() {
  int i = m_count - 1;
  CanimPoly *poly = &m_polys[i];
  MeshFace *prims = PRIMS50(gModels->m_items[m_model]);
  int *idx = &m_prims[i];
  u32 *c0 = poly->m_rgb;

  do {
    MeshFace *p = &prims[*idx];
    int k;

    if ((p->m_flags & 0x20004) == 0x20000) {
      *c0 &= 0xFF000000;
      *c0 |= (u32)p->m_colours & 0xFFFFFF;
    }
    k = (p->m_flags & 0x18000000) >> 27;
    do {
      u8 *ca, *cb;

      if ((p->m_flags & 0x20004) == 0x20004) {
        ((u32 *)poly)[k + 2] &= 0xFF000000;
        ((u32 *)poly)[k + 2] |= p->m_colours[k] & 0xFFFFFF;
      }
      // k + poly, then + 4: the original adds the index first (poly->m_v + k
      // gives poly + k shared with ca, then + 4 in another order).
      cb = &((u8 *)k)[(int)poly];
      cb += 4;
      ca = &poly->m_u[k];
      switch (k) {
      case 0:
        *cb = p->m_tex.m_u0;
        *ca = p->m_tex.m_v0;
        break;
      case 1:
        *cb = p->m_tex.m_u1;
        *ca = p->m_tex.m_v1;
        break;
      case 2:
        *cb = p->m_tex.m_u2;
        *ca = p->m_tex.m_v2;
        break;
      case 3:
        *cb = p->m_tex.m_u3;
        *ca = p->m_tex.m_v3;
        break;
      }
    } while (--k >= 0);
    c0 -= 9;
    poly--;
    idx--;
  } while (--i >= 0);
}

/* The model's primitives given the key's polygons' colours and UVs. */
int CanimSide::SetPrims(CanimSideKey *s, int *m) {
  int i = m_count - 1;
  CanimPoly *a = &s->m_polys[i];
  int *idx = &m_prims[i];
  MeshFace *prims = PRIMS50(m);

  do {
    MeshFace *p = &prims[*idx];
    int k;

    if ((p->m_flags & 0x20004) == 0x20000) {
      *(u32 *)&p->m_colours &= 0xFF000000;
      *(u32 *)&p->m_colours |= a->m_rgb[0] & 0xFFFFFF;
    }
    k = (p->m_flags & 0x18000000) >> 27;
    do {
      u8 ca, cb;

      if ((p->m_flags & 0x20004) == 0x20004) {
        p->m_colours[k] &= 0xFF000000;
        p->m_colours[k] |= ((u32 *)a)[k + 2] & 0xFFFFFF;
      }
      ca = a->m_u[k];
      cb = a->m_v[k];
      switch (k) {
      case 0:
        p->m_tex.m_u0 = ca;
        p->m_tex.m_v0 = cb;
        break;
      case 1:
        p->m_tex.m_u1 = ca;
        p->m_tex.m_v1 = cb;
        break;
      case 2:
        p->m_tex.m_u2 = ca;
        p->m_tex.m_v2 = cb;
        break;
      case 3:
        p->m_tex.m_u3 = ca;
        p->m_tex.m_v3 = cb;
        break;
      }
    } while (--k >= 0);
    a--;
    idx--;
  } while (--i >= 0);
  return 1;
}

/* The model's primitives given the colours between the key's polygons and its
 * own, by its progress. */
// Each colour is b + (a - b) * t / 0x10000 written out, b's read first: an
// inline taking a and b evaluates a's address first, and the loop's pointers
// into b then come after a's. The corners' colours go through their words'
// addresses (((u8 *)&a->m_rgb[k])[j]), which keeps a + k * 4 + 8 for the first
// byte and a + k * 4 for the others, as the original. b is declared and stepped
// before a, which gives its pointers the original's registers.
int CanimSide::BlendPrims(CanimSideKey *s, int *m) {
  int i = m_count - 1;
  CanimPoly *b = &m_polys[i];
  CanimPoly *a = &s->m_polys[i];
  int *idx = &m_prims[i];
  MeshFace *prims = PRIMS50(m);

  do {
    MeshFace *p = &prims[*idx];
    u32 f;
    int k;
    int c = a->m_tpage; // stored as read (the original's sh of the loaded byte)

    if (c == 0x40) {
      p->m_tex.m_tpage = c;
      FaceSetTexturePage((BackdropFace *)p);
    }
    f = p->m_flags;
    if ((f & 0x20004) == 0x20000) {
      p->m_rgb[0] = b->m_rgbc[0][0] +
                    (a->m_rgbc[0][0] - b->m_rgbc[0][0]) * m_progress / 0x10000;
      p->m_rgb[1] = b->m_rgbc[0][1] +
                    (a->m_rgbc[0][1] - b->m_rgbc[0][1]) * m_progress / 0x10000;
      p->m_rgb[2] = b->m_rgbc[0][2] +
                    (a->m_rgbc[0][2] - b->m_rgbc[0][2]) * m_progress / 0x10000;
    }
    k = (f & 0x18000000) >> 27;
    do {
      u8 ca, cb;

      if ((p->m_flags & 0x20004) == 0x20004) {
        ((u8 *)&p->m_colours[k])[0] =
            ((u8 *)&b->m_rgb[k])[0] +
            (((u8 *)&a->m_rgb[k])[0] - ((u8 *)&b->m_rgb[k])[0]) * m_progress /
                0x10000;
        ((u8 *)&p->m_colours[k])[1] =
            ((u8 *)&b->m_rgb[k])[1] +
            (((u8 *)&a->m_rgb[k])[1] - ((u8 *)&b->m_rgb[k])[1]) * m_progress /
                0x10000;
        ((u8 *)&p->m_colours[k])[2] =
            ((u8 *)&b->m_rgb[k])[2] +
            (((u8 *)&a->m_rgb[k])[2] - ((u8 *)&b->m_rgb[k])[2]) * m_progress /
                0x10000;
      }
      ca = b->m_u[k] + (a->m_u[k] - b->m_u[k]) * m_progress / 0x10000;
      cb = b->m_v[k] + (a->m_v[k] - b->m_v[k]) * m_progress / 0x10000;
      switch (k) {
      case 0:
        p->m_tex.m_u0 = ca;
        p->m_tex.m_v0 = cb;
        break;
      case 1:
        p->m_tex.m_u1 = ca;
        p->m_tex.m_v1 = cb;
        break;
      case 2:
        p->m_tex.m_u2 = ca;
        p->m_tex.m_v2 = cb;
        break;
      case 3:
        p->m_tex.m_u3 = ca;
        p->m_tex.m_v3 = cb;
        break;
      }
    } while (--k >= 0);
    b--;
    a--;
    idx--;
  } while (--i >= 0);
  return 1;
}

/* Was chunk_51's head: CanimSide's update, CanimVertex
 * (docs/matching/issue-52-langimg-chunk51.md) */

void VecMulToV(Vector3 *d, Vector3 *s, int k) __asm__("VecMulTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void SVecSubToV(SVECTOR *d, SVECTOR *a, SVECTOR *b) __asm__("SVecSubTo");

extern "C" {
// This file's copy of anim.h's PosFromVec, an SVECTOR set from a Vector3,
// written at its end (docs/decomp.md, "Renaming")
void PosFromVec_51(SVECTOR *d, Vector3 *s);

// A model's points (gModels' item, mesh.h's Model): CanimVertex moves them
#define POINTS51(m) ((SVECTOR *)((Model *)(m))->m_mesh->m_points)
// SVecAddTo returns its destination, but CanimVertex::ApplyKey and
// CanimVertex::Update were built against a void declaration (with the pointer
// return, CanimVertex::Update's first copy loads x and y into $v0 and $v1 the
// other way round)
void SVecAddToV(SVECTOR *d, SVECTOR *a, SVECTOR *b) __asm__("SVecAddTo");
}

int CanimSide::Update() {
  int r = 0;

  if (CanimBase::Update()) {
    CanimSideKey *a = (CanimSideKey *)m_nextKey;
    CanimSideKey *b = (CanimSideKey *)m_endKey;

    if (a || b) {
      int *t = gModels->m_items[m_model];

      if (!a) {
        a = b;
      }
      if (m_duration <= 0) {
        r = SetPrims(a, t);
      } else {
        r = BlendPrims(a, t);
      }
    }
  }
  return r;
}

CanimKey *CanimSide::NewKey() { return new CanimSideKey; }

CanimVertexKey::CanimVertexKey() { m_points = 0; }

CanimVertex::CanimVertex() { Clear(); }

void CanimVertex::Clear() {
  m_id = 2;
  m_model = -1;
  m_keys = 0;
  m_points = 0;
  m_count = 0;
  m_offset = 0;
}

CanimVertex::~CanimVertex() {
  if (m_points) {
    __builtin_vec_delete(m_points);
    m_points = 0;
  }
}

/* The step started: with a key, snapped to it, or its points kept (as
 * CanimVertex::KeepState); then the base's start. */
void CanimVertex::Start(int a, int b, int c, int d) {
  if (m_key) {
    if (c) {
      ApplyKey();
    } else {
      SVECTOR r;
      SVECTOR *pr = &r;
      int i = m_count - 1;
      int *idx = &m_points[i];
      SVECTOR *out = &m_start[i];
      SVECTOR *pts = POINTS51(gModels->m_items[m_model]);

      do {
        int k = *idx--;

        out--;
        SVecSubToV(&r, &pts[k], &m_offset[k]);
        {
          short x = r.vx;
          short y = pr->vy;
          short z = pr->vz;

          out[1].vx = x;
          out[1].vy = y;
          out[1].vz = z;
        }
      } while (--i >= 0);
    }
  }
  CanimBase::Start(a, b, c, d);
}

/* At its key at once: each point, from the last, the key's point moved by its
 * offset (SVecAddTo) into the model's points, and the key's point kept as the
 * step's start. */
void CanimVertex::ApplyKey() {
  if (m_key) {
    SVECTOR a;
    SVECTOR *pa = &a;
    int i = m_count - 1;
    SVECTOR *from = &((CanimVertexKey *)m_key)->m_points[i];
    SVECTOR *out = &m_start[i];
    int *idx = &m_points[i];
    SVECTOR *pts = POINTS51(gModels->m_items[m_model]);

    do {
      int k = *idx--;

      SVecAddToV(&a, &m_offset[k], from--);
      out--;
      {
        short x = a.vx;
        short y = pa->vy;
        short z = pa->vz;

        pts[k].vx = x;
        pts[k].vy = y;
        pts[k].vz = z;
      }
      {
        short x = from[1].vx;
        short y = from[1].vy;
        short z = from[1].vz;

        out[1].vx = x;
        out[1].vy = y;
        out[1].vz = z;
      }
    } while (--i >= 0);
  }
}

/* Its points kept as the step's start: each, from the last, its model point (by
 * its index) less its offset (SVecSubTo). */
void CanimVertex::KeepState() {
  SVECTOR r;
  SVECTOR *pr = &r;
  int i = m_count - 1;
  int *idx = &m_points[i];
  SVECTOR *out = &m_start[i];
  SVECTOR *pts = POINTS51(gModels->m_items[m_model]);

  do {
    int k = *idx--;

    out--;
    SVecSubToV(&r, &pts[k], &m_offset[k]);
    {
      short x = r.vx;
      short y = pr->vy;
      short z = pr->vz;

      out[1].vx = x;
      out[1].vy = y;
      out[1].vz = z;
    }
  } while (--i >= 0);
}

/* The model's points set from the key's (with a duration, m_progress of the way
 * from the step's start); 1 if they were set. */
int CanimVertex::Update() {
  int r = 0;

  if (CanimBase::Update()) {
    CanimVertexKey *sa = (CanimVertexKey *)m_nextKey;
    CanimVertexKey *sb = (CanimVertexKey *)m_endKey;

    if (sa || sb) {
      CanimVertexKey *src = sa ? sa : sb;

      if (m_duration <= 0) {
        SVECTOR a;
        SVECTOR *pa = &a;
        int i = m_count - 1;
        SVECTOR *from = &src->m_points[i];
        SVECTOR *pts = POINTS51(gModels->m_items[m_model]);
        int *idx = &m_points[i];

        do {
          int k = *idx--;

          SVecAddToV(&a, &m_offset[k], from--);
          {
            short x = a.vx;
            short y = pa->vy;
            short z = pa->vz;

            pts[k].vx = x;
            pts[k].vy = y;
            pts[k].vz = z;
          }
        } while (--i >= 0);
        r = 1;
      } else {
        SVECTOR a;
        Vector3 w, v;
        SVECTOR *pa = &a;
        Vector3 *pw = &w;
        int i = m_count - 1;
        SVECTOR *from = &src->m_points[i];
        SVECTOR *off = &m_start[i];
        SVECTOR *pts = POINTS51(gModels->m_items[m_model]);
        int *idx = &m_points[i];

        do {
          int k = *idx--;
          SVECTOR *d;

          SVecSubToV(&a, (SVECTOR *)from, (SVECTOR *)off);
          {
            int y = pa->vy;
            int x = a.vx;
            int z;

            v.vx = x;
            z = pa->vz;
            v.vy = y;
            w.vx = x;
            w.vy = y;
            v.vz = z;
            w.vz = z;
          }
          VecMulToV(&v, pw, m_progress);
          from--;
          {
            int x = v.vx;
            int y = v.vy;
            int z = v.vz;

            w.vx = x;
            w.vy = y;
            w.vz = z;
          }
          VecShr(pw, 16);
          d = &pts[k];
          SVecAddToV(pa, &m_offset[k], off);
          off--;
          {
            short x = a.vx;
            short y = pa->vy;
            short z = pa->vz;

            d->vx = x;
            d->vy = y;
            d->vz = z;
          }
          PosFromVec_51(pa, (Vector3 *)pw);
          SVecAdd(d, pa);
        } while (--i >= 0);
        r = 1;
      }
    }
  }
  return r;
}

CanimKey *CanimVertex::NewKey() { return new CanimVertexKey; }

void PosFromVec_51(SVECTOR *d, Vector3 *s) {
  short x = s->vx;
  short y = s->vy;
  short z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

/* The file's data (0x800C873C): the animation table and the object animated,
 * then the vtables of its classes, CanimBase, CanimMoveCamera, CanimMove,
 * CanimSide and CanimVertex. */
CanimTable *gCobjetAnims = 0;
Cobjet *gCobjetAnimated = 0;
// The entries, the methods by their symbols (a table can't take a method's
// address as a function)
#define VT(name, sym) void name(void) asm(sym);
VT(CanimBaseDtorVt, "_._9CanimBase")
VT(CanimBaseNewKeyVt, "NewKey__9CanimBase")
VT(CanimBaseUpdateVt, "Update__9CanimBase")
VT(CanimBaseApplyKeyVt, "ApplyKey__9CanimBase")
VT(CanimBaseKeepStateVt, "KeepState__9CanimBase")
VT(CanimBaseStartVt, "Start__9CanimBaseiiii")
VT(CanimMoveCameraDtorVt, "_._15CanimMoveCamera")
VT(CanimMoveCameraUpdateVt, "Update__15CanimMoveCamera")
VT(CanimMoveDtorVt, "_._9CanimMove")
VT(CanimMoveNewKeyVt, "NewKey__9CanimMove")
VT(CanimMoveUpdateVt, "Update__9CanimMove")
VT(CanimMoveApplyKeyVt, "ApplyKey__9CanimMove")
VT(CanimMoveKeepStateVt, "KeepState__9CanimMove")
VT(CanimMoveStartVt, "Start__9CanimMoveiiii")
VT(CanimSideDtorVt, "_._9CanimSide")
VT(CanimSideNewKeyVt, "NewKey__9CanimSide")
VT(CanimSideUpdateVt, "Update__9CanimSide")
VT(CanimSideApplyKeyVt, "ApplyKey__9CanimSide")
VT(CanimSideKeepStateVt, "KeepState__9CanimSide")
VT(CanimSideStartVt, "Start__9CanimSideiiii")
VT(CanimVertexDtorVt, "_._11CanimVertex")
VT(CanimVertexNewKeyVt, "NewKey__11CanimVertex")
VT(CanimVertexUpdateVt, "Update__11CanimVertex")
VT(CanimVertexApplyKeyVt, "ApplyKey__11CanimVertex")
VT(CanimVertexKeepStateVt, "KeepState__11CanimVertex")
VT(CanimVertexStartVt, "Start__11CanimVertexiiii")
#undef VT

// clang-format off
VtEntry gCanimBaseVtable_def[7] __asm__("_vt.9CanimBase") = {
    VT_NONE, VT_FUNC(CanimBaseDtorVt), VT_FUNC(CanimBaseNewKeyVt), VT_FUNC(CanimBaseUpdateVt),
    VT_FUNC(CanimBaseApplyKeyVt), VT_FUNC(CanimBaseKeepStateVt), VT_FUNC(CanimBaseStartVt),
};
VtEntry gCanimMoveCameraVtable_def[7] __asm__("_vt.15CanimMoveCamera") = {
    VT_NONE, VT_FUNC(CanimMoveCameraDtorVt), VT_FUNC(CanimMoveNewKeyVt), VT_FUNC(CanimMoveCameraUpdateVt),
    VT_FUNC(CanimMoveApplyKeyVt), VT_FUNC(CanimMoveKeepStateVt), VT_FUNC(CanimMoveStartVt),
};
VtEntry gCanimMoveVtable_def[7] __asm__("_vt.9CanimMove") = {
    VT_NONE, VT_FUNC(CanimMoveDtorVt), VT_FUNC(CanimMoveNewKeyVt), VT_FUNC(CanimMoveUpdateVt),
    VT_FUNC(CanimMoveApplyKeyVt), VT_FUNC(CanimMoveKeepStateVt), VT_FUNC(CanimMoveStartVt),
};
VtEntry gCanimSideVtable_def[7] __asm__("_vt.9CanimSide") = {
    VT_NONE, VT_FUNC(CanimSideDtorVt), VT_FUNC(CanimSideNewKeyVt), VT_FUNC(CanimSideUpdateVt),
    VT_FUNC(CanimSideApplyKeyVt), VT_FUNC(CanimSideKeepStateVt), VT_FUNC(CanimSideStartVt),
};
VtEntry gCanimVertexVtable_def[7] __asm__("_vt.11CanimVertex") = {
    VT_NONE, VT_FUNC(CanimVertexDtorVt), VT_FUNC(CanimVertexNewKeyVt), VT_FUNC(CanimVertexUpdateVt),
    VT_FUNC(CanimVertexApplyKeyVt), VT_FUNC(CanimVertexKeepStateVt), VT_FUNC(CanimVertexStartVt),
};
// clang-format on
