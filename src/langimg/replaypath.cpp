#include "cdaudio.h"
#include "common.h"
#include "gte.h"
#include "langimg/bikesound.h"
#include "langimg/replay.h"
#include "langimg/scenesound.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/track.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"

/* The game's code built with GCC 2.91.66: the replay paths (ReplayPath*,
 * ReplayHist*, ...). One original file (docs/source_files.md): it starts after
 * the bike sounds' static initializer (SfxStaticInit), the old chunk_46's (and
 * chunk_47's) tail. No data of its own.
 * (docs/matching/issue-48-langimg-chunk47.md) */

/* Was chunk_47 (docs/matching/issue-48-langimg-chunk47.md) */

void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

extern "C" {
#define ENTS47 ((BikeSounds *)&gBikeSoundsSmall)
}
/* The file's data (0x800C8450): a word nothing reads. It comes after the bike
 * sounds' vtables, which end their file. */
int D_800C8450 = 0;

static inline short Sin47(int a) { return gSinCosTable[a & 0xFFF][1]; }

static inline short Cos47(int a) { return gSinCosTable[a & 0xFFF][0]; }

static inline void VecZero(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

static inline void SVecZero(SVECTOR *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

// A vector's words as a short vector, all read before the stores
static inline void SVecFromL47(SVECTOR *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecCopy(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

// A bump's strength (0x80: a hard one) as a volume
static inline int Bump47(u8 h) {
  int v = h << 1;

  if (v >= 0) {
    if (v < 0x100) {
      return v;
    }
    return 0xFF;
  }
  return 0;
}

// A one-shot sound started at full volume
static inline void Play47(SfxWorld *w, int id) {
  int n = SndWorldPlay(w, id, 0);

  SndWorldSetVolume(w, n, 0x7F);
  SndWorldRestart(w, n);
}
ReplayPath::ReplayPath() {
  m_stream.Clear();
  Reset(1);
  m_written = 0;
}

ReplayPath::~ReplayPath() {
  Free();
  m_stream.Free();
}

void ReplayPath::Alloc() {
  BitStream *c = &m_stream;

  if (!c->HasBuffer()) {
    c->Alloc(0x2800, 0, 0, 0, 0);
  }
}

void ReplayPath::Free() {
  BitStream *c = &m_stream;

  if (c->HasBuffer()) {
    c->Free();
  }
}

int ReplayPath::HasRoom() { return m_stream.Left() < 0x1C; }

int ReplayPathHasFrames(int *q) { return q[1] < q[0] - 1; }

ReplayPath *ReplayPath::Copy(ReplayPath *src) {
  int i;

  if (m_stream.HasBuffer() && src->m_stream.HasBuffer()) {
    m_stream.Copy(&src->m_stream);
    m_written = src->m_written;
    m_F0 = src->m_F0;
    for (i = 0; i < 8; i++) {
      m_F4[i] = src->m_F4[i];
    }
    Rewind();
  }
  return this;
}

/* The frames written cleared. */
void ReplayPathClearWritten(int *p) { *p = 0; }

void ReplayPath::Reset(int a) {
  Vector3 z;
  int i;

  m_ticks = 0;
  m_read = 0;
  m_lastTime = 0;
  m_time = 0;
  m_step = 0;
  m_playTime = 0;
  VecZero(&z);
  VecCopy(&m_posHist.m_value, &z);
  VecCopyL(&m_posHist.m_diff, &m_posHist.m_value);
  VecZero(&z);
  VecCopy(&m_angHist.m_value, &z);
  VecCopyL(&m_angHist.m_diff, &m_angHist.m_value);
  if (a) {
    m_F0 = -1;
    for (i = 0; i < 8; i++) {
      m_114 = -1;
    }
  }
}

void ReplayPath::Clear() {
  Reset(1);
  m_written = 0;
  m_stream.Open(2);
}

void ReplayPath::Rewind() {
  Reset(0);
  m_stream.Open(1);
}

/* A frame written: each part a bit (present or not), then its values. */
void ReplayPath::WriteFrame(ReplayPathFrame *f) {
  BitStream *s = &m_stream;
  int has;

  has = f->m_stepChange != 0;
  s->Write(1, has);
  if (has) {
    s->WriteVar(f->m_stepChange, 4, 7, 0x20, -1);
  }
  has = (f->m_pos.vx | f->m_pos.vy | f->m_pos.vz | f->m_angles.vx |
         f->m_angles.vy | f->m_angles.vz) != 0;
  s->Write(1, has);
  if (has) {
    s->WriteVar(f->m_pos.vx, 4, 7, 10, 0x20, -1);
    s->WriteVar(f->m_pos.vy, 4, 7, 10, 0x20, -1);
    s->WriteVar(f->m_pos.vz, 4, 7, 10, 0x20, -1);
    s->WriteVar(f->m_angles.vx, 3, 5, 7, 9, 0x20, -1);
    s->WriteVar(f->m_angles.vy, 3, 5, 7, 9, 0x20, -1);
    s->WriteVar(f->m_angles.vz, 3, 5, 7, 9, 0x20, -1);
  }
  m_written++;
}

/* A frame read back, its absent parts zero. */
void ReplayPath::ReadFrame(ReplayPathFrame *f) {
  if (m_stream.Read(1)) {
    f->m_stepChange = m_stream.ReadVar(4, 7, 0x20, -1);
  } else {
    f->m_stepChange = 0;
  }
  if (m_stream.Read(1)) {
    f->m_pos.vx = m_stream.ReadVar(4, 7, 10, 0x20, -1);
    f->m_pos.vy = m_stream.ReadVar(4, 7, 10, 0x20, -1);
    f->m_pos.vz = m_stream.ReadVar(4, 7, 10, 0x20, -1);
    f->m_angles.vx = m_stream.ReadVar(3, 5, 7, 9, 0x20, -1);
    f->m_angles.vy = m_stream.ReadVar(3, 5, 7, 9, 0x20, -1);
    f->m_angles.vz = m_stream.ReadVar(3, 5, 7, 9, 0x20, -1);
  } else {
    {
      Vector3 v;

      VecZero(&v);
      VecCopyL(&f->m_pos, &v);
    }
    {
      SVECTOR sv;

      SVecZero(&sv);
      f->m_angles = sv;
    }
  }
  m_read++;
}

/* The replay's recorder, each tick: every third, the position (scaled) and
 * angle go through their histories and a frame of their changes is written. */
// The position's push is an inline (FromValue47, ReplayHist::FromValue's body):
// its scratch vector's address is then built anew at each call, as the
// original's, and the history's address kept in $s2. The frame's address in a
// pointer local set at the top of the block (pf) is kept in $s3 for the write,
// as the original's. The angle's copy reads the history's three words through
// an inline (lw from &o->m_70, the first folded) as the original. The old sum
// is pinned to the original's $t4 (group D23c): it is live across the angle's
// block move, so the move's scratch registers are $t5-$t7 and a fourth, unused,
// $s5, which the prologue saves, as the original's frame. As a pseudo it took
// $v1 (or $a2), the histories' words shifted a register and the stores came out
// in another order. ReplayHist::FromValue, inlined
static inline void FromValue47(ReplayHist *h, Vector3 *v) {
  Vector3 t;

  VecCopyL(&h->m_last, &h->m_value);
  VecCopyL(&h->m_lastDiff, &h->m_diff);
  VecCopyL(&h->m_value, v);
  VecSubToV(&t, &h->m_value, &h->m_last);
  VecCopyL(&h->m_diff, &t);
  VecSubToV(&t, &h->m_diff, &h->m_lastDiff);
  VecCopyL(&h->m_diff2, &t);
}
void ReplayPath::Record(int dt, Vector3 pos, SVECTOR ang) {
  ReplayPathFrame f;
  Vector3 p;
  SVECTOR a;
  int e;

  if (!m_stream.HasBuffer() || HasRoom()) {
    return;
  }
  m_time += dt;
  if (m_ticks == 0) {
    ReplayPathFrame *pf = &f;
    register int old asm("$12"); // the original's $t4 (see above)

    p = pos;
    a = ang;
    VecMulFix(&p, 0x32);
    a.vx >>= 4;
    a.vy >>= 4;
    a.vz >>= 4;
    FromValue47(&m_posHist, &p);
    {
      Vector3 t;

      t.vx = a.vx;
      t.vy = a.vy;
      t.vz = a.vz;
      m_angHist.FromValue(&t);
    }
    VecCopyL(&f.m_pos, &m_posHist.m_diff2);
    {
      SVECTOR sv;

      SVecFromL47(&sv, &m_angHist.m_diff2);
      f.m_angles = sv;
    }
    e = m_time - m_lastTime;
    old = m_step;
    m_lastStep = old;
    m_step = e;
    m_lastTime = m_time;
    f.m_stepChange = e - old;
    WriteFrame(pf);
    m_ticks = 3;
  }
  m_ticks--;
}

// The last frame read made the one before
static inline void Prev47(ReplayPath *o, Vector3 *pv, Vector3 *cv) {
  o->m_last.m_stepChange = o->m_frame.m_stepChange;
  VecCopyL(pv, cv);
  o->m_last.m_angles = o->m_frame.m_angles;
}

// ReplayHist::FromDiff (a history pushed, the sums from the newest change)
static inline void Push47(ReplayHist *h, Vector3 *v) {
  Vector3 t;

  VecCopyL(&h->m_last, &h->m_value);
  VecCopyL(&h->m_lastDiff, &h->m_diff);
  VecCopyL(&h->m_diff2, v);
  VecAddToV(&t, &h->m_diff2, &h->m_lastDiff);
  VecCopyL(&h->m_diff, &t);
  VecAddToV(&t, &h->m_diff, &h->m_last);
  VecCopyL(&h->m_value, &t);
}

// The angle pushed through its history as a long vector
static inline void PushA47(ReplayHist *h, SVECTOR *a) {
  Vector3 t;

  t.vx = a->vx;
  t.vy = a->vy;
  t.vz = a->vz;
  h->FromDiff(&t);
}

// The angle history's newest as the angle
static inline void GetA47(SVECTOR *a, ReplayHist *h) {
  int x = h->m_value.vx;
  int y = h->m_value.vy;
  int z = h->m_value.vz;
  SVECTOR sv;

  sv.vx = x;
  sv.vy = y;
  sv.vz = z;
  *a = sv;
}

// The angle back to its scale
static inline void Shl47(SVECTOR *a) {
  int x = a->vx;
  int y = a->vy;
  int z = a->vz;

  a->vx = x << 4;
  a->vy = y << 4;
  a->vz = z << 4;
}

// IR plus IR0 times the vector in MAC (gpl 1)
#define GTE_GPL47() __asm__("nop\n\tnop\n\t.word 0x4BA8003E")

// The frames' position and angle go to the inlines as their own addresses
// (&o->m_C4.m_04, not a pointer set before the loop): the loop hoists the
// addresses into saved registers, and CSE reads each first word through the
// object (0xC8($s3)), as the original. The pointers for the interpolation are
// set after the loop, the position's words read into locals first. The angle
// words go through ints, which keeps the original's lw and lh.
/* The replay player, each tick: frames read up to the time reached, the
 * position and angle interpolated between the last two. */
int ReplayPath::Play(int dt, Vector3 *pos, SVECTOR *ang) {
  int r = 0;
  Vector3 *pv, *cv;
  SVECTOR *ca;

  if (m_stream.HasBuffer() && !HasRoom()) {
    m_playTime += dt;
    while (m_time < m_playTime && !HasRoom()) {
      int d, e;

      Prev47(this, &m_last.m_pos, &m_frame.m_pos);
      ReadFrame(&m_frame);
      Push47(&m_posHist, &m_frame.m_pos);
      PushA47(&m_angHist, &m_frame.m_angles);
      VecCopyL(&m_frame.m_pos, &m_posHist.m_value);
      GetA47(&m_frame.m_angles, &m_angHist);
      VecMulFix(&m_frame.m_pos, 0x51EB8);
      Shl47(&m_frame.m_angles);
      if (m_read == 1) {
        Prev47(this, &m_last.m_pos, &m_frame.m_pos);
      }
      d = m_step;
      e = m_frame.m_stepChange + d;
      m_lastStep = d;
      m_step = e;
      m_lastTime = m_time;
      m_time += e;
    }
    pv = &m_last.m_pos;
    cv = &m_frame.m_pos;
    ca = &m_frame.m_angles;
    {
      int k = ((m_playTime - m_lastTime) << 12) / (m_time - m_lastTime);
      int x, y, z;
      int px, py, pz;
      SVECTOR *pa;

      {
        int ax = pv->vx;
        int ay = pv->vy;
        int az = pv->vz;
        int bx = cv->vx;
        int by = cv->vy;
        int bz = cv->vz;

        pos->vx = ax + MULSHIFT(bx - ax, k, 12);
        pos->vy = ay + MULSHIFT(by - ay, k, 12);
        pos->vz = az + MULSHIFT(bz - az, k, 12);
      }
      x = ca->vx;
      y = ca->vy;
      z = ca->vz;
      pa = &m_last.m_angles;
      px = pa->vx;
      py = pa->vy;
      pz = pa->vz;
      GTE_MTC2(px, 25);
      GTE_MTC2(py, 26);
      GTE_MTC2(pz, 27);
      GTE_MTC2(k, 8);
      x -= px;
      y -= py;
      z -= pz;
      while (x > 0x800) {
        x -= 0x1000;
      }
      while (y > 0x800) {
        y -= 0x1000;
      }
      while (z > 0x800) {
        z -= 0x1000;
      }
      while (x < -0x800) {
        x += 0x1000;
      }
      while (y < -0x800) {
        y += 0x1000;
      }
      while (z < -0x800) {
        z += 0x1000;
      }
      GTE_MTC2(x, 9);
      GTE_MTC2(y, 10);
      GTE_MTC2(z, 11);
      GTE_GPL47();
      GTE_MFC2(x, 9);
      GTE_MFC2(y, 10);
      GTE_MFC2(z, 11);
      r = 1;
      ang->vx = x;
      ang->vy = y;
      ang->vz = z;
    }
  }
  return r;
}

void ReplayHist::FromDiff(Vector3 *v) {
  Vector3 t;

  VecCopyL(&m_last, &m_value);
  VecCopyL(&m_lastDiff, &m_diff);
  VecCopyL(&m_diff2, v);
  VecAddToV(&t, &m_diff2, &m_lastDiff);
  VecCopyL(&m_diff, &t);
  VecAddToV(&t, &m_diff, &m_last);
  VecCopyL(&m_value, &t);
}

void ReplayHist::FromValue(Vector3 *v) {
  Vector3 t;

  VecCopyL(&m_last, &m_value);
  VecCopyL(&m_lastDiff, &m_diff);
  VecCopyL(&m_value, v);
  VecSubToV(&t, &m_value, &m_last);
  VecCopyL(&m_diff, &t);
  VecSubToV(&t, &m_diff, &m_lastDiff);
  VecCopyL(&m_diff2, &t);
}

/* Point a's edges, at its half width to either side of it. */
void TrackPointEdges(TrackPathPoint *a, Vector3 *f, Vector3 *b) {
  Vector3 v;
  int s = Sin47(a->m_angle + 0x400);
  int c = Cos47(a->m_angle + 0x400);

  v.vx = (s * a->m_halfWidth) >> 6;
  v.vy = 0;
  v.vz = (c * a->m_halfWidth) >> 6;
  if (f) {
    f->vx = a->m_x + v.vx;
    f->vy = 0;
    f->vz = a->m_z + v.vz;
  }
  if (b) {
    b->vx = a->m_x - v.vx;
    b->vy = 0;
    b->vz = a->m_z - v.vz;
  }
}

/* How far p is ahead of a, along a's angle (4.12). */
int TrackPointAhead(TrackPathPoint *a, Vector3 *p) {
  int dx = p->vx - a->m_x;
  int dz = p->vz - a->m_z;
  int s = gSinCosTable[a->m_angle & 0xFFF][1];
  int c = gSinCosTable[a->m_angle & 0xFFF][0];

  return MULSHIFT(dx, s, 12) + MULSHIFT(dz, c, 12);
}

/* The angle's sine and cosine, and 0 between. */
void TrackPointDir(TrackPathPoint *a, Vector3 *out) {
  out->vx = gSinCosTable[a->m_angle & 0xFFF][1];
  out->vy = 0;
  out->vz = gSinCosTable[a->m_angle & 0xFFF][0];
}

TrackPathPoint *TrackSectionPoint(TrackSection *l, int i) {
  return &l->m_points[i];
}

TrackPathPoint *TrackSectionFirst(TrackSection *l) {
  return TrackSectionPoint(l, 0);
}

TrackPathPoint *TrackSectionLast(TrackSection *l) {
  return TrackSectionPoint(l, l->m_pointCount - 1);
}

/* Whether key is one of the links' sections, from n on. */
int TrackLinkFind(TrackSection *o, TrackSection *key,
                  TrackSection::TrackSectionLink *n) {
  int found = 0;

next:
  if (n) {
    found = n->m_section == key;
    n = n->m_next;
    if (!found) {
      goto next;
    }
  }
  return found;
}

int TrackSectionIsBehind(TrackSection *o, TrackSection *key) {
  return TrackLinkFind(o, key, &o->m_behind);
}

/* A walk from point pt of section l to the point p is level with: *dist its
 * distance from the point reached, step the direction (back when negative), f
 * whether TrackPointsAround must agree, end the point before pt (then the
 * walks' previous point), lo a point not to pass (then -1). Written in the
 * original's block order with gotos; each walk is a for (;;) whose -1 is
 * hoisted into a saved register by -fmove-all-movables. */
int TrackSectionWalk(TrackSection *l, int pt, Vector3 *p, int *dist, int step,
                     int f, TrackPathPoint *end, int hi, int lo) {
  int r = -1;
  int done = 0;
  int i, j, d;
  TrackPathPoint *cur;

  if (pt == -1) {
    goto out;
  }
  cur = TrackSectionPoint(l, pt);
  if (!cur) {
    goto out;
  }
  *dist = TrackPointAhead(cur, p);
  if (f) {
    int ok = (*dist < 0 && step > 0 && TrackPointsAround(*p, end, cur)) ||
             (*dist >= 0 && step < 0 && TrackPointsAround(*p, cur, end));

    if (ok) {
      goto found;
    }
  }
  if (*dist >= 0) {
    goto ahead;
  }
  if (step > 0) {
    goto fwd;
  }
  if (pt == 0) {
    goto first;
  }
  /* Back, from behind: the first point p is ahead of */
  j = pt - 1;
  if (done) {
    goto fail;
  }
  if (r != -1) {
    goto out;
  }
  for (;;) {
    if (j < 0) {
      goto out;
    }
    if (j == lo) {
      done = 1;
    } else {
      int e;

      end = cur;
      cur = TrackSectionPoint(l, j);
      *dist = e = TrackPointAhead(cur, p);
      if (e >= 0 && (!f || TrackPointsAround(*p, cur, end))) {
        r = j;
      }
    }
    j--;
    if (done) {
      goto fail;
    }
    if (r != -1) {
      goto out;
    }
  }

fwd:
  d = *dist;
  if (pt == l->m_pointCount - 1) {
  none:
    r = -1;
    goto out;
  }
  i = pt + 1;
  if (done) {
    goto b_end;
  }
  if (d >= 0) {
    goto b_found;
  }
b_top:
  if (i >= l->m_pointCount) {
    goto b_end;
  }
  if (i == lo) {
    done = 1;
    goto b_next;
  }
  cur = TrackSectionPoint(l, i);
  d = TrackPointAhead(cur, p);
b_next:
  i++;
  if (done) {
    goto b_end;
  }
  if (d < 0) {
    goto b_top;
  }
b_end:
  if (d < 0) {
    goto none;
  }
b_found:
  if (i == l->m_pointCount - 1) {
    r = pt;
    *dist = d;
    goto out;
  }
  if (done) {
    goto fail;
  }
  if (r != -1) {
    goto out;
  }
  for (;;) {
    if (i >= l->m_pointCount) {
      goto out;
    }
    end = cur;
    if (i == lo) {
      done = 1;
      goto c_next;
    }
    cur = TrackSectionPoint(l, i);
    d = TrackPointAhead(cur, p);
    if (d >= 0) {
      if (i == l->m_pointCount - 1) {
        *dist = d;
        r = l->m_pointCount - 1;
        goto c_next;
      }
    } else if (!f || TrackPointsAround(*p, end, cur)) {
      r = i - 1;
      goto c_next;
    }
    *dist = d;
  c_next:
    i++;
    if (done) {
      goto fail;
    }
    if (r != -1) {
      goto out;
    }
  }

ahead:
  if (step < 0) {
    goto back;
  }
  if (pt == l->m_pointCount - 1) {
  found:
    r = pt;
    goto out;
  }
  i = pt + 1;
  if (done) {
    goto fail;
  }
  if (r != -1) {
    goto out;
  }
  for (;;) {
    if (i >= l->m_pointCount) {
      goto out;
    }
    end = cur;
    if (i == lo) {
      done = 1;
      goto d_next;
    }
    cur = TrackSectionPoint(l, i);
    d = TrackPointAhead(cur, p);
    if (d >= 0) {
      if (i == l->m_pointCount - 1) {
        *dist = d;
        r = l->m_pointCount - 1;
        goto d_next;
      }
    } else if (!f || TrackPointsAround(*p, end, cur)) {
      r = i - 1;
      goto d_next;
    }
    *dist = d;
  d_next:
    i++;
    if (done) {
      goto fail;
    }
    if (r != -1) {
      goto out;
    }
  }

back:
  if (pt == 0) {
  first:
    r = 0;
    goto out;
  }
  if (r != -1) {
    goto out;
  }
  i = pt - 1;
  for (;;) {
    if (i < 0) {
      goto out;
    }
    end = cur;
    if (i == lo) {
      done = 1;
      goto e_next;
    }
    cur = TrackSectionPoint(l, i);
    d = TrackPointAhead(cur, p);
    if (d < 0 && (!f || TrackPointsAround(*p, cur, end))) {
      r = i + 1;
      *dist = d;
      goto e_next;
    }
    *dist = d;
  e_next:
    i--;
    if (r != -1) {
      break;
    }
  }
out:
  if (done) {
  fail:
    r = -1;
  }
  return r;
}
