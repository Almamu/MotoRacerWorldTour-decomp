#include "common.h"
#include "langimg/camera.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/trackcam.h"
#include "langimg/vecmath.h"
#include <inline_c.h>
#include <libgte.h>

/* A view's strips drawn, with the Z averages' scales set from the far plane. */
void WorldView::DrawSectors() {
  int zsf3, zsf4;
  int far, a, b;
  int odd;
  WorldViewSector *p;

  GTE_GET_ZSF(zsf3, zsf4);
  far = gFrustum.m_far >> 12;
  a = 0x8000000 / (far * 3 << 11);
  b = 0x8000000 / (far << 13);
  GTE_CTC2(a, 29);
  GTE_CTC2(b, 30);
  odd = m_frame & 1;
  for (p = (WorldViewSector *)m_sectors.m_used; p != 0; p = p->m_next) {
    if (p->m_frame == m_frame && p->m_done[odd]) {
      WorldViewBlock *s = p->m_block;
      GTE_CTC2(s->m_view.vx, 5);
      GTE_CTC2(s->m_view.vy, 6);
      GTE_CTC2(s->m_view.vz, 7);
      WorldViewProject((int *)s->m_points, p->m_indices, p->m_pointCount);
      if (p->m_ft3[odd]) {
        DrawFT3(p->m_ft3[odd]);
      }
      if (p->m_ft4[odd]) {
        DrawFT4(p->m_ft4[odd]);
      }
      if (p->m_gt3[odd]) {
        DrawGT3(p->m_gt3[odd]);
      }
      if (p->m_gt4[odd]) {
        DrawGT4(p->m_gt4[odd]);
      }
    }
  }
  GTE_SET_ZSF(zsf3, zsf4);
}

/* Whether v is in front of both planes, or of either. */
int TrackCam::InZone(Vector3 *v) {
  if (m_either == 0) {
    if (m_n0.Dot(*v) + m_d0 < 0 || m_n1.Dot(*v) + m_d1 < 0) {
      return 0;
    }
  } else {
    if (m_n0.Dot(*v) + m_d0 < 0 && m_n1.Dot(*v) + m_d1 < 0) {
      return 0;
    }
  }
  return 1;
}

// Where the camera looks from, set
static inline void SetEye(Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  TrackCam::s_viewPosition.vx = x;
  TrackCam::s_viewPosition.vy = y;
  TrackCam::s_viewPosition.vz = z;
}

/* A plane entered: its easing in set up from the camera's move and where it
 * looks from, or the camera put there at once. The cubic and quadratic terms
 * are each one nested expression; the second built in place in r. */
void TrackCam::Enter() {
  s_sinceChange = 0;
  s_prevLens = s_lensAngle;
  if (m_flags & FLAG_EASE_IN) {
    int n = m_easeTime;
    int n2 = n * n;
    int n3 = n2 * n;

    m_flags |= FLAG_EASING;
    Vector3 r = s_eyeMove * n + (s_viewPosition << 1) - (m_pos << 1);
    s_eyeEaseA.Set(r);
    s_eyeEaseA /= n3 >> 8;
    new (&r)
        Vector3(m_pos * 3 - (s_eyeMove * m_easeTime << 1) - s_viewPosition * 3);
    s_eyeEaseB.Set(r);
    s_eyeEaseB /= n2;
    s_eyeEaseC.Set(s_eyeMove);
    s_eyeEaseD.Set(s_viewPosition);
  } else {
    Vector3 r;

    r.Set(0, 0, 0);
    s_lensAngle = m_lensMax;
    m_flags &= ~FLAG_EASING;
    s_eyeMove.Set(r);
    s_viewPosition.Set(m_pos);
  }
}

// And read
static inline void GetEye(int *d) {
  int x = TrackCam::s_viewPosition.vx;
  int y = TrackCam::s_viewPosition.vy;
  int z = TrackCam::s_viewPosition.vz;

  d[0] = x;
  d[1] = y;
  d[2] = z;
}

static inline void MatSetRotX(Matrix *m, int c, int s) {
  m->m[0][0] = 0x1000;
  m->m[1][0] = 0;
  m->m[0][1] = 0;
  m->m[2][0] = 0;
  m->m[0][2] = 0;
  m->m[2][2] = c;
  m->m[1][1] = c;
  m->m[1][2] = -s;
  m->m[2][1] = s;
}

static inline void MatSetRotY(Matrix *m, int a) {
  int cs = rcossin_tbl[a & 0xFFF][1];
  int sn = rcossin_tbl[a & 0xFFF][0];

  m->m[0][2] = sn;
  m->m[1][1] = 0x1000;
  m->m[1][0] = 0;
  m->m[0][1] = 0;
  m->m[2][1] = 0;
  m->m[1][2] = 0;
  m->m[2][2] = cs;
  m->m[0][0] = cs;
  m->m[2][0] = -sn;
}

static inline void MatSetRotZ(Matrix *m, int a) {
  int cs = rcossin_tbl[a & 0xFFF][1];
  int sn = rcossin_tbl[a & 0xFFF][0];

  m->m[2][2] = 0x1000;
  m->m[2][0] = 0;
  m->m[0][2] = 0;
  m->m[2][1] = 0;
  m->m[1][2] = 0;
  m->m[1][1] = cs;
  m->m[0][0] = cs;
  m->m[0][1] = -sn;
  m->m[1][0] = sn;
}

// The camera turned by r: its matrix and translation
static inline void TurnCamera(Camera *c, Matrix *r) {
  Matrix t;

  r->Mul(&c->m_matrix, &t);
  ((Vector3 *)c->m_matrix.t)->RotateGte((Vector3 *)t.t);
  *((Vector3 *)t.t) += *((Vector3 *)r->t);
  c->m_matrix = t;
}

// For TrackCam::Update: the lean d of the way through the zone's turn, the
// turn's span, and the turn at a sine along it. As inlines GCC gives the
// original's registers; written in place, 19 off.
static inline int LeanAt(TrackCam *o, int d, int span) {
  return (o->m_rollMax - o->m_rollMin) * d / span;
}

static inline int YawSpan(TrackCam *o) { return o->m_yawMax - o->m_yawMin; }

static inline int YawAt(TrackCam *o, int span, int s) {
  return o->m_yawMin + (span * (s + 0x1000) >> 13);
}

// The camera along its path (Group 5, wave 6;
// docs/matching/issue-62-langimg-chunk61.md)
void TrackCam::Update(Camera *c, void *m, RaceEntry *b, Vector3 *v,
                      CModuleMr3 *g) {
  Vector3 old = s_viewPosition;
  int f;

  SetEye(&m_pos);
  if (m_flags & FLAG_EASE_IN) {
    if (s_sinceChange < m_easeTime) {
      Vector3 a;
      int n2 = s_sinceChange * s_sinceChange;

      a.vx = s_eyeEaseA.vx;
      a.vy = s_eyeEaseA.vy;
      a.vz = s_eyeEaseA.vz;
      a *= n2 * s_sinceChange >> 8;
      a += s_eyeEaseB * n2;
      a += s_eyeEaseC * s_sinceChange;
      a += s_eyeEaseD;
      s_viewPosition.vx = a.vx;
      s_viewPosition.vy = a.vy;
      s_viewPosition.vz = a.vz;
    } else {
      m_flags &= ~FLAG_EASING;
    }
  }
  GetEye((int *)&c->m_pos);
  s_eyeMove.vx = s_viewPosition.vx;
  s_eyeMove.vy = s_viewPosition.vy;
  s_eyeMove.vz = s_viewPosition.vz;
  s_eyeMove -= s_previousEye;
  s_previousEye.vx = s_viewPosition.vx;
  s_previousEye.vy = s_viewPosition.vy;
  s_previousEye.vz = s_viewPosition.vz;
  if (m_mode == MODE_FOLLOW_LENS || m_mode == MODE_LAG_LENS) {
    Vector3 d = *v;
    int ang;

    d -= s_viewPosition;
    ang = ratan2(0x5000, d.Length());
    if (m_flags & FLAG_EASE_IN) {
      if (s_sinceChange < m_easeTime) {
        ang =
            (ang * s_sinceChange + s_lensAngle * (m_easeTime - s_sinceChange)) /
            m_easeTime;
      } else {
        ang = s_lensAngle;
      }
    } else if (m_mode == MODE_LAG_LENS) {
      ang = s_lensAngle + (ang - s_lensAngle) / m_lensLag;
    }
    if (m_lensMax < ang) {
      s_lensAngle = m_lensMax;
    } else {
      s_lensAngle = ang;
    }
  } else if (m_flags & FLAG_EASE_IN) {
    if (s_lensAngle > m_lensMax || m_easeTime < s_sinceChange) {
      s_lensAngle = m_lensMax;
    } else {
      s_lensAngle = (m_lensMax * s_sinceChange +
                     s_prevLens * (m_easeTime - s_sinceChange)) /
                    m_easeTime;
    }
  } else {
    s_lensAngle = m_lensMax;
  }
  if (s_lensAngle < 100) {
    s_lensAngle = 100;
  }
  switch (m_mode) {
  case MODE_FOLLOW_LENS:
  case MODE_FIXED_LENS:
  case MODE_LAG_LENS: {
    Vector3 d = *v;
    Vector3 x, up, one;

    d.vy += 0x1000;
    d -= c->m_pos;
    up.Set(0, 0x1000, 0);
    x.SetCrossFix(up, d);
    up.SetCrossFix(d, x);
    x.SetLength(13);
    up.SetLength(13);
    d.SetLength(13);
    one.Set(1, 1, 1);
    x += one;
    one.Set(1, 1, 1);
    up += one;
    one.Set(1, 1, 1);
    d += one;
    x >>= 1;
    up >>= 1;
    d >>= 1;
    c->m_matrix.m[0][0] = x.vx;
    c->m_matrix.m[1][0] = x.vy;
    c->m_matrix.m[2][0] = x.vz;
    c->m_matrix.m[0][1] = up.vx;
    c->m_matrix.m[1][1] = up.vy;
    c->m_matrix.m[2][1] = up.vz;
    c->m_matrix.m[0][2] = d.vx;
    c->m_matrix.m[1][2] = d.vy;
    c->m_matrix.m[2][2] = d.vz;
    c->m_matrix.Invert();
    break;
  }
  case MODE_SWING: {
    Vector3 d = *v;
    Matrix r;
    int span, len;

    d.vy += 0x1000;
    d -= c->m_pos;
    d.Normalize();
    span = YawSpan(this);
    len = MathSqrt(d.vx * d.vx + d.vz * d.vz);
    if (len) {
      int ang, y;

      ang =
          YawAt(this, span, rcossin_tbl[(s_sinceChange * m_swing) & 0xFFF][0]);
      m_yaw = ang & 0xFFF;
      MatSetRotY(&c->m_matrix, ang & 0xFFF);
      MatSetRotX(&r, len, d.vy);
      TurnCamera(c, &r);
      if (!span) {
        y = m_rollMax;
      } else {
        y = LeanAt(this, ang - m_yawMin, span) + m_rollMin;
      }
      MatSetRotZ(&r, y);
      TurnCamera(c, &r);
    }
    break;
  }
  }
  c->m_matrix.t[0] = c->m_matrix.t[1] = c->m_matrix.t[2] = 0;
  f = gFrustum.m_farMax + gFrustum.m_farMax / 2;
  gFrustum.SetView(f, s_lensAngle, 0x800, 0);
  gRace->m_frustums->SetView(f, s_lensAngle, 0x800, 0);
  s_sinceChange++;
  if (m_flags & FLAG_HIDE_BIKE) {
    b->m_hidden = 1;
  } else {
    b->m_hidden = 0;
  }
}
