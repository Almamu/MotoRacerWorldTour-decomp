#include "langimg/motobase.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: a bike's model object's base class,
 * the class CobjetMotoHumain derives from (docs/source_files.md). One original
 * file: the old chunk_38's tail and chunk_41's head, from the constructor
 * (0x80062E40) to this file's copy of MatRotationSV (an inline, written at the
 * end of the file). Its data is the three tables of speeds and the class's
 * vtable (0x800C7644-0x800C7684). */

void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");

void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

extern "C" {
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_41(void *o, short *v);

extern short gRevsSpeedTables; // three tables of speeds, by kind
extern short gRevsSpeedTable1;
extern short gRevsSpeedTable2;
}

static inline void VecSet40(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

static inline void VecZero40(Vector3 *v) {
  v->vz = 0;
  v->vy = 0;
  v->vx = 0;
}

static inline void SVecZero40(short *v) {
  v[2] = 0;
  v[1] = 0;
  v[0] = 0;
}

static inline void VecCopyL40(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

/* The constructor: Cobjet's, the vtable, its fields. */
MotoBase::MotoBase() {
  m_5A = 1;
  m_topSpeed = 0x1E000;
  m_human = 0;
  m_entry = 0;
  m_spinTime = 0;
  m_spin = 0;
  m_stepped = 0;
  m_rearColl = 0;
  m_frontColl = 0;
  m_behindColl = 0;
  m_aheadColl = 0;
  m_bodyColl = 0;
  m_cockpitPitch = 0;
  m_flags |= 0x1000000;
  VecZero40(&m_pos);
  SVecZero40(&m_rx);
  Reset();
}

/* The destructor: the vtable, the five states freed, then Cobjet's. */
MotoBase::~MotoBase() {
  if (m_bodyColl) {
    delete m_bodyColl;
    m_bodyColl = 0;
  }
  if (m_aheadColl) {
    delete m_aheadColl;
    m_aheadColl = 0;
  }
  if (m_behindColl) {
    delete m_behindColl;
    m_behindColl = 0;
  }
  if (m_frontColl) {
    delete m_frontColl;
    m_frontColl = 0;
  }
  if (m_rearColl) {
    delete m_rearColl;
    m_rearColl = 0;
  }
}

/* Everything moving reset. */
void MotoBase::Reset() {
  m_sinceCrash = 10000;
  m_stepped = 0;
  m_sinceHit = 10000;
  m_spinTime = 0;
  VecZero40(&m_lastPos);
  VecZero40(&m_rearPos);
  VecZero40(&m_frontPos);
  VecSet40(&m_floorNormal, 0, 0x1000, 0);
  VecSet40(&m_forwardAxis, 0, 0x1000, 0);
  m_onGround = 3;
  m_groundHistory = 0;
  m_groundCount = 0;
  m_groundPitch = 0;
  m_offRoad = 0;
  m_144 = 0;
  m_far = 0;
  m_14E = 0;
  VecZero40(&m_avoidEased);
  VecZero40(&m_avoidPush);
  VecZero40(&m_180);
  VecZero40(&m_18C);
  VecZero40(&m_avoidVel);
  VecZero40(&m_avoidVelDecay);
  m_avoidSpeed = 0;
  m_sideOffset = 0;
  m_justPlaced = 0;
  ResetDrive(this);
  RacePosInit(&m_racePos);
}

// Static, on o: a workaround needs o to step (below), which this can't
void MotoBase::ResetDrive(MotoBase *o) {
  o->m_spin = 0;
  o->m_frontWheelAngle = 0;
  o->m_frontWheelRate = 0;
  o->m_rearWheelAngle = 0;
  o->m_rearWheelRate = 0;
  o->m_wheelSpeed = 0;
  o->m_moveSpeed = 0;
  o->m_forwardSpeed = 0;
  VecZero40(&o->m_baseVelocity);
  // A workaround (the permuter's): with o stepped and back, the vector's
  // address takes $v0 and the first 0x199 is loaded after its stores, as in the
  // original; without it GCC loads the constant first and the address goes to
  // $v1 (13 off).
  o++;
  o--;
  o->m_idleRevs = 0x199;
  o->m_revsShown = o->m_hudSpeed = 0x199;
  o->m_onGround = 3;
  o->m_frontRiseSpeed = 0;
  o->m_accel = 0;
  o->m_offRoad = 0;
  o->m_gearShown = 0;
  o->m_groundPitch = 0;
  o->m_steerAngle = 0;
  o->m_barAngle = 0;
  o->m_yawOffset = 0;
  o->m_throttleHeld = 0;
  o->m_throttleOn = 0;
  o->m_braking = 1;
  o->m_steerDir = 0;
  VecZero40(&o->m_moveVel);
  o->KeepLast();
  o->m_60 = o->m_5F;
  o->m_wallHitVolume = 0;
  o->m_bumpVolume = 0;
  o->m_landVolume = 0;
  o->m_5F = 0;
}

/* The current values kept as the last ones. */
void MotoBase::KeepLast() {
  VecCopyL40(&m_lastRearPos, &m_rearPos);
  VecCopyL40(&m_lastFrontPos, &m_frontPos);
  m_lastForwardSpeed = m_forwardSpeed;
  m_lastGearShown = m_gearShown;
  m_wasBraking = m_braking;
  m_lastOnGround = m_onGround;
  if (m_rearColl && m_rearColl->m_face) {
    m_lastRearSurface = RearSurface();
  } else {
    m_lastRearSurface = 0;
  }
}

void MotoBase::RevsFromSpeed() {
  int v;
  int i;
  short *t;
  int s;

  m_accel = (m_forwardSpeed - m_lastForwardSpeed) / gTimerFrameMs;
  if (m_forwardSpeed <= m_lastForwardSpeed) {
    m_braking = 1;
    m_throttleHeld = 0;
    m_throttleOn = 0;
  } else {
    m_braking = 0;
    m_throttleHeld = 1;
    m_throttleOn = 1;
  }
  v = m_forwardSpeed / (m_topSpeed / 4096);
  if (v >= 0x1000) {
    v = 0xFFF;
  }
  i = 1;
  if (m_motorKind == 0) {
    t = &gRevsSpeedTables;
  } else if (m_motorKind == 1) {
    t = &gRevsSpeedTable1;
  } else {
    t = &gRevsSpeedTable2;
  }
  while (*t < v) {
    t++;
    i++;
  }
  m_gearShown = i;
  s = v * *t / 4096;
  m_revsShown = s;
  m_revs = m_revsShown =
      m_idleRevs + (0x1000 - m_idleRevs) * m_revsShown / 4096;
}

// VecShrTo returns its destination, but this caller was built against a void
// declaration (with the pointer return, the last copy's $v0 and $v1 swap)
void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");

/* 0x84 = ((0x64 - 0x78) * (gTimerFrameRate >> 6)) >> 6, per component. */
void MotoBase::UpdateVelocity() {
  Vector3 c;
  Vector3 b;
  Vector3 a;
  Vector3 *pa = &a;
  Vector3 *pb = &b;

  VecSubTo(pa, &m_pos, (Vector3 *)&m_lastPos);
  VecMulTo(pb, pa, gTimerFrameRate >> 6);
  VecShrToV(&c, pb, 6);
  VecCopyL40(&m_moveVel, &c);
}

int MotoBase::GetSteerAngle() { return m_steerAngle; }

void MotoBase::SetSteerAngle(int v) { m_steerAngle = v; }

int MotoBase::GetBarAngle() { return m_barAngle; }

void MotoBase::SetBarAngle(int v) { m_barAngle = v; }

/* The angle in 4096ths of a turn. */
int MotoBase::BarTurn() { return (m_barAngle << 12) / 25736; }

// An empty method in two vtables: its vector, passed by value in $a1-$a3,
// goes to its stack home (the stores are ordinary insns, so one fills the
// jr delay slot). A varargs function saves $a0 too.
void MotoBase::Bounce(Vector3 v, int k) {}

void MotoBase::GetPlace(int *a, int *b) {
  if (a) {
    *a = m_racePos.m_sec1;
  }
  if (b) {
    *b = m_racePos.m_pt1;
  }
}

// A vector copied with all three loads first (chunk_46's VecCopyL)
static inline void VecCopyL41(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// A turn about y alone, from r's heading made unit length (stored by columns)
static inline void Yaw41(MATRIX *m, MATRIX *r) {
  int a = r->m[0][2];
  int b = r->m[2][2];
  int l = MathSqrt(a * a + b * b);

  if (l) {
    l = 0x1000000 / l;
  }
  a = a * l >> 12;
  b = b * l >> 12;
  m->m[0][0] = b;
  m->m[1][0] = 0;
  m->m[2][0] = -a;
  m->m[0][1] = 0;
  m->m[1][1] = 0x1000;
  m->m[2][1] = 0;
  m->m[0][2] = a;
  m->m[1][2] = 0;
  m->m[2][2] = b;
  m->t[2] = 0;
  m->t[1] = 0;
  m->t[0] = 0;
}

static inline void SetV41(Vector3 *v, int x, int y, int z) {
  v->vx = x;
  v->vy = y;
  v->vz = z;
}

// The cell at p, or none
static inline CollFace *Cell41At(CollSurface *g, Vector3 *p) {
  CollFace *c = 0;
  int k = CollSurfaceFindFace(g, p, 0, 0);

  if (k != -1) {
    c = &g->m_faces[k];
  }
  return c;
}

// A state given a new cell (the old one kept) and position
static inline void Push41(CollPos *s, CollFace *c, Vector3 *p) {
  CollFace *old = s->m_face;

  s->m_face = c;
  s->m_lastFace = (int)old;
  VecCopyL41(&s->m_pos, p);
}

// A vector turned by m, and moved: one call each, so their address arguments
// are rebuilt at each call (MotoBase::PlaceColl)
static inline void Mul41(MATRIX *m, Vector3 *w, Vector3 *v) {
  VecRotate(m, w, v);
}
static inline void Add41(Vector3 *v, Vector3 *t) { VecAdd(v, t); }
/* The cells under the object and at 0x147A to either side, pushed into its
 * states. The two turns' calls are one-call inlines, so &v is built for each
 * (its register born only at VecAddTo), with &m.t taken between the first two
 * calls and &out before the turn. */
void MotoBase::PlaceColl(CollSurface *g) {
  Vector3 p;
  MATRIX m;
  MATRIX r;
  Vector3 out;
  Vector3 v;
  Vector3 w;
  Vector3 w2;
  CollFace *c;
  Vector3 *pos;
  Vector3 *mt;
  Vector3 *po;

  m_justPlaced = 0;
  p = m_pos;
  pos = &m_pos;
  c = Cell41At(g, &p);
  Push41(m_bodyColl, c, &p);
  MatRotationSV_41(&r, &m_rx);
  r.t[2] = 0;
  r.t[1] = 0;
  r.t[0] = 0;
  Yaw41(&m, &r);
  po = &out;
  SetV41(&w, 0, 0, 0x147A);
  Mul41(&m, &w, &v);
  mt = (Vector3 *)m.t;
  Add41(&v, mt);
  VecAddToV(po, pos, &v);
  VecCopyL41(&p, &out);
  c = Cell41At(g, &p);
  Push41(m_aheadColl, c, &p);
  Push41(m_frontColl, c, &p);
  SetV41(&w2, 0, 0, 0x147A);
  Mul41(&m, &w2, &v);
  Add41(&v, mt);
  VecSubTo(&out, pos, &v);
  VecCopyL41(&p, &out);
  c = Cell41At(g, &p);
  Push41(m_behindColl, c, &p);
  Push41(m_rearColl, c, &p);
}

static inline void StCopy41(CollPos *d, CollPos *s) {
  d->m_face = s->m_face;
  d->m_lastFace = s->m_lastFace;
  VecCopyL41(&d->m_pos, &s->m_pos);
  VecCopyL41(&d->m_14, &s->m_14);
}

/* The states copied from s. */
void MotoBase::CopyColl(MotoBase *s) {
  StCopy41(m_bodyColl, s->m_bodyColl);
  StCopy41(m_aheadColl, s->m_aheadColl);
  StCopy41(m_behindColl, s->m_behindColl);
  StCopy41(m_rearColl, s->m_rearColl);
  StCopy41(m_frontColl, s->m_frontColl);
}

int MotoBase::FrontSurface() {
  int r = 0;

  if (m_frontColl && m_frontColl->m_face) {
    r = m_frontColl->m_face->m_surface;
  }
  return r;
}

int MotoBase::RearSurface() {
  int r = 0;

  if (m_rearColl && m_rearColl->m_face) {
    r = m_rearColl->m_face->m_surface;
  }
  return r;
}

int MotoBase::Speed() { return m_hudSpeed; }

/* Each bike of mode 2 in turn: the others within range ahead and behind passed
 * to MotoBase::Avoid. */
void MotoBase::AvoidBikes(MotoBase *o, CModuleMr3 *g) {
  RaceEntry *self = o->m_entry;
  int k;

  switch (g->m_race->m_settings->m_discipline) {
  case 1:
  case 4:
    k = 0x3000;
    break;
  case 2:
  case 5:
  case 6:
    k = 0x4000;
    break;
  case 3:
  case 7:
  case 8:
    k = 0x2000;
    break;
  }
  do {
    if (!o->m_far) {
      Track *t;
      RacePos *at;

      // Four loop levels weigh t's set (refs 16 -> 20 over its
      // life), so t outranks o for the saved registers as in the
      // original ($s1 for t, $s2 for o).
      do {
        do {
          do {
            do {
              t = g->m_track;
            } while (0);
          } while (0);
        } while (0);
      } while (0);
      // TrackGap's first argument pinned to $a0 and set before the second test
      // and at the end of the first loop's body, not in the loop's test: reorg
      // fills the second test's delay slot with the first copy (backward scan),
      // the jump into the loop with at (set after b), and the body's last
      // branch with the second copy, as the original. As a plain argument the
      // copy starts the test and the jump takes it from there (at then lands in
      // the first test's slot).
      register Track *ta asm("$4");

      if (t->m_enabled && (ta = t, o->m_racePos.m_next)) {
        RaceEntry *b = o->m_racePos.m_prev;
        MotoBase *p;
        int d;

        at = &o->m_racePos;
        while (p = b->m_bike, d = TrackGap(ta, at, &p->m_racePos),
               d <= t->m_aiLookAhead) {
          if (d < -0x1FFF) {
            break;
          }
          {
            int *pos = (int *)&p->m_pos;
            u8 *vel = (u8 *)&p->m_baseVelocity;
            int sp = p->m_moveSpeed;

            o->Avoid(pos, vel, sp, k, p, d);
          }
          b = p->m_racePos.m_prev;
          if (b == o->m_entry) {
            break;
          }
          ta = t; // $a0 again for the next TrackGap (the call above took it)
        }
        b = o->m_racePos.m_next;
        while (p = b->m_bike, d = TrackGap(t, at, &p->m_racePos),
               d <= t->m_aiLookAhead) {
          if (d <= 0) {
            break;
          }
          {
            int *pos = (int *)&p->m_pos;
            u8 *vel = (u8 *)&p->m_baseVelocity;
            int sp = p->m_moveSpeed;

            o->Avoid(pos, vel, sp, k, p, d);
          }
          b = p->m_racePos.m_next;
          if (b == o->m_entry) {
            break;
          }
        }
      }
    }
    o = o->m_racePos.m_next->m_bike;
  } while (((o->m_entry->m_flags << 26) >> 27) == 2 && self != o->m_entry);
}

// A vector copied field by field
static inline void VecCopy41(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

/* Another bike close by (at pos, heading dir, at speed a, d along the track):
 * this one's push away from it and its speed limit behind it. */
void MotoBase::Avoid(int *pos_p, u8 *dir_p, int a, int k, MotoBase *other,
                     int d) {
  Vector3 dn, w, u, d2, v, r, t, e, n, side, f, h, x, g;
  Vector3 *pos = (Vector3 *)pos_p;
  Vector3 *dir = (Vector3 *)dir_p;
  int dot, sa, sp, len, s1, flag, lim, hi, lo;
  Vector3 *dst;
  Vector3 *pw;
  Vector3 *pu;

  if (m_entry->m_bike->m_human) {
    return;
  }
  dn = *dir;
  sa = a;
  sp = m_moveSpeed;
  VecNormalize(&dn);
  w = m_pos;
  pu = &u;
  VecMulTo(&d2, &dn, 2);
  VecAddToV(&u, pos, &d2);
  VecSub(&w, &u);
  w.vy = 0;
  if (d < 0) {
    w.vx = -w.vx;
    w.vz = -w.vz;
  }
  u = m_baseVelocity;
  u.vy = 0;
  v = *dir;
  v.vy = 0;
  VecSubTo(&r, &m_pos, pos);
  VecSubTo(&t, &v, &u);
  dot = VecDotFix(&r, &t);
  VecDotFix(pu, &w);
  len = VecLength(&r);
  flag = 0;
  if (dot > 0x400) {
    flag = 1;
  } else if (dot > 0 && len < 0x5000) {
    flag = 1;
  } else if (VecDotFix(&r, &u) < 0 && len < 0x3000) {
    flag = 1;
  }
  VecCopyL41(&w, &r);
  if (!flag) {
    return;
  }
  e = u;
  VecSub(&e, &v);
  if (VecDotFix(&e, &w) < 0) {
    int l = VecLength(&e);

    if (gRace->m_race->m_settings->m_discipline == 7) {
      lim = l;
      lim <<= 3;
    } else {
      lim = l;
      lim <<= 1;
    }
    if (lim > 0x40000) {
      lim = 0x40000;
    }
  } else {
    lim = 0;
  }
  if (lim < 0x4000) {
    lim = 0x4000;
  }
  VecNegTo(&n, &u);
  VecNormalize(&n);
  VecPerpY(&side, &n);
  {
    int p = (VecDotFix(&n, &w) << 12) / lim;
    int q = (VecDotFix(&side, &w) << 12) / 0x3000;

    s1 = MathSqrt(q * q + p * p);
  }
  if (s1 < 0xD55) {
    s1 = 0xD55;
  }
  {
    int c = s1 > 0x1000 ? 0x1000 : s1;

    if (c < m_avoidSpeed) {
      m_avoidSpeed = c;
    }
  }
  if (!s1) {
    s1 = 1;
  }
  s1 = 0x1000000 / s1;
  f = u;
  s1 *= 10000;
  s1 >>= 12;
  VecNormalize(&f);
  VecMul(&f, VecDotFix(&f, &w));
  VecShr(&f, 12);
  VecSub(&w, &f);
  if (k < s1) {
    s1 = k;
  } else if (s1 < -k) {
    s1 = -k;
  }
  pw = &w;
  VecNormalize(pw);
  VecMul(pw, s1);
  VecShr(pw, 12);
  w.vy = 0;
  h.vx = u.vz;
  h.vy = 0;
  h.vz = -u.vx;
  if (VecDotFix(&h, pw) > 0) {
    dst = &m_180;
  } else {
    dst = &m_18C;
  }
  if (other && a >= sp + 0x800) {
    VecShrToV(&h, pw, 2);
    VecAdd(&m_avoidPush, &h);
    VecShrToV(&h, pw, 2);
    VecAdd(dst, &h);
  } else {
    VecAdd(&m_avoidPush, pw);
    VecAdd(dst, pw);
  }
  hi = 0x2000;
  lo = 0x1000;
  if (other && other->m_human) {
    if (gRace->m_race->m_settings->m_discipline == 2) {
      hi = 0x2800;
    } else {
      hi = 0x4000;
    }
    lo = 0x1800;
  }
  if (sp > 0x1000 && len < hi) {
    int c = VecDotFix(&e, &w);

    if (sa && c < 0) {
      Vector3 *q;
      int l;
      Vector3 *px;

      h = v;
      VecNormalize(&h);
      l = VecLength(&u);
      q = &m_avoidVel;
      VecCopyL41(q, &h);
      VecMul(q, l >> 4);
      VecShr(q, 8);
      px = &x;
      VecNegTo(&g, &u);
      VecAddToV(px, &g, q);
      VecCopyL41(q, &x);
      if (lo < len) {
        VecMulFix(q, ((hi - len) << 12) / (hi - lo));
      }
      VecShrToV(px, q, 4);
      VecCopy41(&m_avoidVelDecay, &x);
    }
  }
}

void MotoBase::KeepGround() {
  if (++m_groundCount > 16) {
    m_groundCount = 16;
  }
  m_groundHistory <<= 2;
  m_groundHistory |= m_onGround & 3;
}

void MatRotationSV_41(void *o, short *v) {
  MatRotation((MATRIX *)o, v[0], v[1], v[2]);
}

/* The file's data (0x800C7644): the three tables of speeds, then the vtable. */
short gRevsSpeedTables_def[6] __asm__("gRevsSpeedTables") = {
    0x07D7, 0x0999, 0x0B85, 0x0D47, 0x0F33, 0x1000};
short gRevsSpeedTable1_def[6] __asm__("gRevsSpeedTable1") = {
    0x0666, 0x0999, 0x0B85, 0x0DEB, 0x1000, 0x0000};
short gRevsSpeedTable2_def[8] __asm__("gRevsSpeedTable2") = {
    0x0666, 0x08CC, 0x0C00, 0x0EB8, 0x1000, 0, 0, 0};

// The vtable's entries, the methods by their symbols (a table can't take a
// method's address as a function)
void MotoBaseDtorVt(MotoBase *o, int f) asm("_._8MotoBase");
void MotoBaseBounceVt(MotoBase *o, Vector3 n,
                      int k) asm("Bounce__8MotoBaseG7Vector3i");

// clang-format off
VtEntry gMotoBaseVtable_def[3] __asm__("_vt.8MotoBase") = {VT_NONE, VT_FUNC(MotoBaseDtorVt), VT_FUNC(MotoBaseBounceVt)};
// clang-format on
