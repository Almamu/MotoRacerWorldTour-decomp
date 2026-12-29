#include "common.h"
#include "gte.h"
#include "langimg/camera.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/trackcam.h"
#include "langimg/vecmath.h"
#include "psyq.h"

// Vectors kept as three small words each (read through $gp one by one): the
// eye's easing in is the cubic Cubic t^3 + Quad t^2 + Linear t + Start, t the
// frames since it began
extern int gTrackCamMoveX, gTrackCamMoveY, gTrackCamMoveZ; // its move
extern int gTrackCamCubicX, gTrackCamCubicY, gTrackCamCubicZ;
extern int gTrackCamQuadX, gTrackCamQuadY, gTrackCamQuadZ;
extern int gTrackCamLinearX, gTrackCamLinearY, gTrackCamLinearZ;
extern int gTrackCamStartX, gTrackCamStartY, gTrackCamStartZ;
extern int gTrackCamEyeX, gTrackCamEyeY,
    gTrackCamEyeZ; // where the camera looks from
#define TRACKCAM_VEC(a) ((Vector3 *)&a)
extern int gFrustumFarMax;

extern "C" {}

/* A view's strips drawn, with the Z averages' scales set from the far plane. */
void WorldView::DrawSectors() {
  int zsf3, zsf4;
  int far, a, b;
  int odd;
  WorldViewSector *p;

  GTE_GET_ZSF(zsf3, zsf4);
  far = gFrustumFar >> 12;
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

  gTrackCamEyeX = x;
  gTrackCamEyeY = y;
  gTrackCamEyeZ = z;
}

/* A plane entered: its easing in set up from the camera's move and where it
 * looks from, or the camera put there at once. The cubic and quadratic terms
 * are each one nested expression; the second built in place in r. */
void TrackCam::Enter() {
  gTrackCamFrames = 0;
  gTrackCamLensFrom = gTrackCamLens;
  if (m_flags & 1) {
    int n = m_easeTime;
    int n2 = n * n;
    int n3 = n2 * n;

    m_flags |= 0x20;
    Vector3 r = *(TRACKCAM_VEC(gTrackCamMoveX)) * n +
                (*(TRACKCAM_VEC(gTrackCamEyeX)) << 1) - (m_pos << 1);
    (TRACKCAM_VEC(gTrackCamCubicX))->Set(r);
    *(TRACKCAM_VEC(gTrackCamCubicX)) /= n3 >> 8;
    new (&r) Vector3(m_pos * 3 -
                     (*(TRACKCAM_VEC(gTrackCamMoveX)) * m_easeTime << 1) -
                     *(TRACKCAM_VEC(gTrackCamEyeX)) * 3);
    (TRACKCAM_VEC(gTrackCamQuadX))->Set(r);
    *(TRACKCAM_VEC(gTrackCamQuadX)) /= n2;
    (TRACKCAM_VEC(gTrackCamLinearX))->Set(*(TRACKCAM_VEC(gTrackCamMoveX)));
    (TRACKCAM_VEC(gTrackCamStartX))->Set(*(TRACKCAM_VEC(gTrackCamEyeX)));
  } else {
    Vector3 r;

    r.Set(0, 0, 0);
    gTrackCamLens = m_lensMax;
    m_flags &= ~0x20;
    (TRACKCAM_VEC(gTrackCamMoveX))->Set(r);
    (TRACKCAM_VEC(gTrackCamEyeX))->Set(m_pos);
  }
}

// And read
static inline void GetEye(int *d) {
  int x = gTrackCamEyeX;
  int y = gTrackCamEyeY;
  int z = gTrackCamEyeZ;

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
  Vector3 old = *TRACKCAM_VEC(gTrackCamEyeX);
  int f;

  SetEye(&m_pos);
  if (m_flags & 1) {
    if (gTrackCamFrames < m_easeTime) {
      Vector3 a, t;
      int n2 = gTrackCamFrames * gTrackCamFrames;

      a.vx = gTrackCamCubicX;
      a.vy = gTrackCamCubicY;
      a.vz = gTrackCamCubicZ;
      a *= n2 * gTrackCamFrames >> 8;
      t.SetMul(*(TRACKCAM_VEC(gTrackCamQuadX)), n2);
      a += t;
      t.SetMul(*(TRACKCAM_VEC(gTrackCamLinearX)), gTrackCamFrames);
      a += t;
      a += *(TRACKCAM_VEC(gTrackCamStartX));
      gTrackCamEyeX = a.vx;
      gTrackCamEyeY = a.vy;
      gTrackCamEyeZ = a.vz;
    } else {
      m_flags &= ~0x20;
    }
  }
  GetEye((int *)&c->m_pos);
  gTrackCamMoveX = gTrackCamEyeX;
  gTrackCamMoveY = gTrackCamEyeY;
  gTrackCamMoveZ = gTrackCamEyeZ;
  *(TRACKCAM_VEC(gTrackCamMoveX)) -= *(TRACKCAM_VEC(gTrackCamLastX));
  gTrackCamLastX = gTrackCamEyeX;
  gTrackCamLastY = gTrackCamEyeY;
  gTrackCamLastZ = gTrackCamEyeZ;
  if (m_mode == 0 || m_mode == 4) {
    Vector3 d = *v;
    int ang;

    d -= *(TRACKCAM_VEC(gTrackCamEyeX));
    ang = ratan2(0x5000, d.Length());
    if (m_flags & 1) {
      if (gTrackCamFrames < m_easeTime) {
        ang = (ang * gTrackCamFrames +
               gTrackCamLens * (m_easeTime - gTrackCamFrames)) /
              m_easeTime;
      } else {
        ang = gTrackCamLens;
      }
    } else if (m_mode == 4) {
      ang = gTrackCamLens + (ang - gTrackCamLens) / m_lensLag;
    }
    if (m_lensMax < ang) {
      gTrackCamLens = m_lensMax;
    } else {
      gTrackCamLens = ang;
    }
  } else if (m_flags & 1) {
    if (gTrackCamLens > m_lensMax || m_easeTime < gTrackCamFrames) {
      gTrackCamLens = m_lensMax;
    } else {
      gTrackCamLens = (m_lensMax * gTrackCamFrames +
                       gTrackCamLensFrom * (m_easeTime - gTrackCamFrames)) /
                      m_easeTime;
    }
  } else {
    gTrackCamLens = m_lensMax;
  }
  if (gTrackCamLens < 100) {
    gTrackCamLens = 100;
  }
  switch (m_mode) {
  case 0:
  case 1:
  case 4: {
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
  case 2: {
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

      ang = YawAt(this, span,
                  rcossin_tbl[(gTrackCamFrames * m_swing) & 0xFFF][0]);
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
  f = gFrustumFarMax + gFrustumFarMax / 2;
  ((Frustum *)&gFrustumSmall)->SetView(f, gTrackCamLens, 0x800, 0);
  gRace->m_frustums->SetView(f, gTrackCamLens, 0x800, 0);
  gTrackCamFrames++;
  if (m_flags & 4) {
    b->m_hidden = 1;
  } else {
    b->m_hidden = 0;
  }
}
