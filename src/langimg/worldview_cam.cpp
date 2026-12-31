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
  int far, triScale, quadScale;
  int odd;
  WorldViewSector *sector;

  GTE_GET_ZSF(zsf3, zsf4);
  far = gFrustum.m_far >> 12;
  triScale = 0x8000000 / (far * 3 << 11);
  quadScale = 0x8000000 / (far << 13);
  GTE_CTC2(triScale, 29);  // ZSF3
  GTE_CTC2(quadScale, 30); // ZSF4
  odd = m_frame & 1;
  for (sector = m_sectors.m_used; sector != 0; sector = sector->m_next) {
    if (sector->m_frame == m_frame && sector->m_done[odd]) {
      WorldViewBlock *block = sector->m_block;
      GTE_CTC2(block->m_view.vx, 5); // TRX, TRY, TRZ
      GTE_CTC2(block->m_view.vy, 6);
      GTE_CTC2(block->m_view.vz, 7);
      WorldView::Project(block->m_points, sector->m_indices,
                         sector->m_pointCount);
      if (sector->m_ft3[odd]) {
        DrawFT3(sector->m_ft3[odd]);
      }
      if (sector->m_ft4[odd]) {
        DrawFT4(sector->m_ft4[odd]);
      }
      if (sector->m_gt3[odd]) {
        DrawGT3(sector->m_gt3[odd]);
      }
      if (sector->m_gt4[odd]) {
        DrawGT4(sector->m_gt4[odd]);
      }
    }
  }
  GTE_SET_ZSF(zsf3, zsf4);
}

/* Whether pos is in front of both planes, or of either. */
int TrackCam::InZone(Vector3 *pos) {
  if (m_either == 0) {
    if (m_n0.Dot(*pos) + m_n0Offset < 0 || m_n1.Dot(*pos) + m_n1Offset < 0) {
      return 0;
    }
  } else {
    if (m_n0.Dot(*pos) + m_n0Offset < 0 && m_n1.Dot(*pos) + m_n1Offset < 0) {
      return 0;
    }
  }
  return 1;
}

// Where the camera looks from, set
inline void TrackCam::SetEye(Vector3 *eye) {
  int x = eye->vx;
  int y = eye->vy;
  int z = eye->vz;

  s_viewPosition.vx = x;
  s_viewPosition.vy = y;
  s_viewPosition.vz = z;
}

/* A plane entered: its easing in set up from the camera's move and where it
 * looks from, or the camera put there at once. The cubic and quadratic terms
 * are each one nested expression; the second built in place in ease. */
void TrackCam::Enter() {
  s_sinceChange = 0;
  s_prevLens = s_lensAngle;
  if (m_flags & FLAG_EASE_IN) {
    int easeTime = m_easeTime;
    int easeTimeSq = easeTime * easeTime;
    int easeTimeCube = easeTimeSq * easeTime;

    m_flags |= FLAG_EASING;
    Vector3 ease = s_eyeMove * easeTime + (s_viewPosition << 1) - (m_pos << 1);
    s_eyeEaseA.Set(ease);
    s_eyeEaseA /= easeTimeCube >> 8;
    new (&ease)
        Vector3(m_pos * 3 - (s_eyeMove * m_easeTime << 1) - s_viewPosition * 3);
    s_eyeEaseB.Set(ease);
    s_eyeEaseB /= easeTimeSq;
    s_eyeEaseC.Set(s_eyeMove);
    s_eyeEaseD.Set(s_viewPosition);
  } else {
    Vector3 ease;

    ease.Set(0, 0, 0);
    s_lensAngle = m_lensMax;
    m_flags &= ~FLAG_EASING;
    s_eyeMove.Set(ease);
    s_viewPosition.Set(m_pos);
  }
}

// And read
inline void TrackCam::GetEye(Vector3 *eye) {
  int x = s_viewPosition.vx;
  int y = s_viewPosition.vy;
  int z = s_viewPosition.vz;

  eye->vx = x;
  eye->vy = y;
  eye->vz = z;
}

inline void Matrix::SetRotationX(int cosine, int sine) {
  m[0][0] = ONE;
  m[1][0] = 0;
  m[0][1] = 0;
  m[2][0] = 0;
  m[0][2] = 0;
  m[2][2] = cosine;
  m[1][1] = cosine;
  m[1][2] = -sine;
  m[2][1] = sine;
}

// The camera turned by rot: its matrix and translation
inline void Camera::Turn(Matrix *rot) {
  Matrix turned;

  rot->Mul(&m_matrix, &turned);
  ((Vector3 *)m_matrix.t)->RotateGte((Vector3 *)turned.t);
  *((Vector3 *)turned.t) += *((Vector3 *)rot->t);
  m_matrix = turned;
}

// For TrackCam::Update: the lean yawOffset of the way through the zone's turn,
// the turn's span, and the turn at a sine along it. As inlines GCC gives the
// original's registers; written in place, 19 off.
inline int TrackCam::LeanAt(int yawOffset, int span) {
  return (m_rollMax - m_rollMin) * yawOffset / span;
}

inline int TrackCam::YawSpan() { return m_yawMax - m_yawMin; }

inline int TrackCam::YawAt(int span, int swingSine) {
  return m_yawMin + (span * (swingSine + ONE) >> 13);
}

// The camera along its path (Group 5, wave 6;
// docs/matching/issue-62-langimg-chunk61.md)
void TrackCam::Update(Camera *camera, void *body, RaceEntry *entry,
                      Vector3 *target, CModuleMr3 *module) {
  Vector3 old = s_viewPosition;
  int farDist;

  SetEye(&m_pos);
  if (m_flags & FLAG_EASE_IN) {
    if (s_sinceChange < m_easeTime) {
      Vector3 eye;
      int sinceSq = s_sinceChange * s_sinceChange;

      eye.vx = s_eyeEaseA.vx;
      eye.vy = s_eyeEaseA.vy;
      eye.vz = s_eyeEaseA.vz;
      eye *= sinceSq * s_sinceChange >> 8;
      eye += s_eyeEaseB * sinceSq;
      eye += s_eyeEaseC * s_sinceChange;
      eye += s_eyeEaseD;
      s_viewPosition.vx = eye.vx;
      s_viewPosition.vy = eye.vy;
      s_viewPosition.vz = eye.vz;
    } else {
      m_flags &= ~FLAG_EASING;
    }
  }
  GetEye(&camera->m_pos);
  s_eyeMove.vx = s_viewPosition.vx;
  s_eyeMove.vy = s_viewPosition.vy;
  s_eyeMove.vz = s_viewPosition.vz;
  s_eyeMove -= s_previousEye;
  s_previousEye.vx = s_viewPosition.vx;
  s_previousEye.vy = s_viewPosition.vy;
  s_previousEye.vz = s_viewPosition.vz;
  if (m_mode == MODE_FOLLOW_LENS || m_mode == MODE_LAG_LENS) {
    Vector3 toTarget = *target;
    int lens;

    toTarget -= s_viewPosition;
    lens = ratan2(5 * ONE, toTarget.Length());
    if (m_flags & FLAG_EASE_IN) {
      if (s_sinceChange < m_easeTime) {
        lens = (lens * s_sinceChange +
                s_lensAngle * (m_easeTime - s_sinceChange)) /
               m_easeTime;
      } else {
        lens = s_lensAngle;
      }
    } else if (m_mode == MODE_LAG_LENS) {
      lens = s_lensAngle + (lens - s_lensAngle) / m_lensLag;
    }
    if (m_lensMax < lens) {
      s_lensAngle = m_lensMax;
    } else {
      s_lensAngle = lens;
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
  if (s_lensAngle < 100) { // the narrowest lens
    s_lensAngle = 100;
  }
  switch (m_mode) {
  case MODE_FOLLOW_LENS:
  case MODE_FIXED_LENS:
  case MODE_LAG_LENS: {
    Vector3 toTarget = *target;
    Vector3 side, up, rounding;

    toTarget.vy += ONE;
    toTarget -= camera->m_pos;
    up.Set(0, ONE, 0);
    side.SetCrossFix(up, toTarget);
    up.SetCrossFix(toTarget, side);
    side.SetLength(13);
    up.SetLength(13);
    toTarget.SetLength(13);
    rounding.Set(1, 1, 1);
    side += rounding;
    rounding.Set(1, 1, 1);
    up += rounding;
    rounding.Set(1, 1, 1);
    toTarget += rounding;
    side >>= 1;
    up >>= 1;
    toTarget >>= 1;
    camera->m_matrix.m[0][0] = side.vx;
    camera->m_matrix.m[1][0] = side.vy;
    camera->m_matrix.m[2][0] = side.vz;
    camera->m_matrix.m[0][1] = up.vx;
    camera->m_matrix.m[1][1] = up.vy;
    camera->m_matrix.m[2][1] = up.vz;
    camera->m_matrix.m[0][2] = toTarget.vx;
    camera->m_matrix.m[1][2] = toTarget.vy;
    camera->m_matrix.m[2][2] = toTarget.vz;
    camera->m_matrix.Invert();
    break;
  }
  case MODE_SWING: {
    Vector3 toTarget = *target;
    Matrix rot;
    int span, flatLength;

    toTarget.vy += ONE;
    toTarget -= camera->m_pos;
    toTarget.Normalize();
    span = YawSpan();
    flatLength =
        MathSqrt(toTarget.vx * toTarget.vx + toTarget.vz * toTarget.vz);
    if (flatLength) {
      int yaw, roll;

      yaw = YawAt(span, rcossin_tbl[(s_sinceChange * m_swing) & 0xFFF][0]);
      m_yaw = yaw & 0xFFF;
      camera->m_matrix.SetRotationY(yaw & 0xFFF);
      rot.SetRotationX(flatLength, toTarget.vy);
      camera->Turn(&rot);
      if (!span) {
        roll = m_rollMax;
      } else {
        roll = LeanAt(yaw - m_yawMin, span) + m_rollMin;
      }
      rot.SetRotationZ(roll);
      camera->Turn(&rot);
    }
    break;
  }
  }
  camera->m_matrix.t[0] = camera->m_matrix.t[1] = camera->m_matrix.t[2] = 0;
  farDist = gFrustum.m_farMax + gFrustum.m_farMax / 2;
  gFrustum.SetView(farDist, s_lensAngle, 0x800, 0); // 0x800, 0: ScaleModels's
  gRace->m_frustums->SetView(farDist, s_lensAngle, 0x800, 0);
  s_sinceChange++;
  if (m_flags & FLAG_HIDE_BIKE) {
    entry->m_hidden = 1;
  } else {
    entry->m_hidden = 0;
  }
}
