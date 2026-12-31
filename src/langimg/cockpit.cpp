#include "langimg/cockpit.h"
#include "common.h"
#include "langimg/anim.h"
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/envmap.h"
#include "langimg/faceanim.h"
#include "langimg/racepanel.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include <libgte.h>
#include <string.h>

/* The cockpit view (cockpit.h; docs/matching/issue-18-langimg-chunk17.md). */

/* The overheat light's frames (cockpit.h), the file's data (0x800C4D78) */
int gCockpitBlink = 0;

void Cockpit::Reset(RaceEntry *entry) {
  if (m_on) {
    m_model.m_draw = gAnimDrawByKind[m_model.m_model->m_kind];
    ResetPose(entry);
    m_mats[0].Identity();
    m_mats[1].Identity();
    m_mats[2].Identity();
  }
}

void Cockpit::Update(RaceEntry *entry) {
  int i = 0;

  if (m_on) {
    s8 *speedText = (s8 *)Singleton<RacePanel>::Get()->m_speed;
    CobjetMotoHumain *bike = entry->RiderBike();
    int index;
    RaceEntry *player;
    CobjetMotoHumain *playerBike;
    int gear, blink, beep;

    index = strlen((char *)speedText);
    for (; i < COCKPIT_SPEED_DIGITS; i++) {
      index--;
      m_digits[i].SetFrame(index >= 0 ? speedText[index] - '0' : 0);
    }
    m_units->SetFrame(gGameState.m_settings.m_speedUnits == 0); // 0: mph
    player = gRace->m_race->EntryAt(gRace->m_playerEntry[0]);
    playerBike = player->RiderBike();
    // the heat's 0 to ONE (its top) to the frames below COCKPIT_HEAT_STEPS
    m_heatGauge->SetFrame(playerBike->m_heat * COCKPIT_HEAT_STEPS / (ONE + 1));
    // overheated: the light blinks over eight frames (off for three), the
    // alarm at the start of each
    blink = (gCockpitBlink + 1) & 7;
    gCockpitBlink = blink;
    index = playerBike->m_overheated && !(blink < 3);
    beep = 0;
    if (playerBike->m_overheated) {
      beep = blink == 0;
    }
    if (beep) {
      Sfx::Play(Sfx::SOUND_ALARM, SFX_VOLUME_MAX);
    }
    m_overheatLight->SetFrame(index);
    {
      Quaternion barTurn, revTurn;

      m_barAngle = (m_barAngle + bike->BarTurn()) >> 1;
      barTurn.FromAxis(&m_barAxis, m_barAngle);
      barTurn.ToMatrix(&m_mats[0]);
      revTurn.FromAxis(&m_revAxis, (bike->m_revsShown * m_revGain) << 4 >> 16);
      revTurn.ToMatrix(&m_mats[1]);
    }
    gear = player->RiderBike()->m_gearShown;
    if (bike->m_braking) {
      PoseTo(&m_poses[POSE_BRAKE]);
      m_shiftSteps = 0;
    } else if (!m_shiftSteps) {
      if (gear != m_gear) {
        m_gear = gear;
        if (gear) {
          m_shiftSteps = COCKPIT_SHIFT_STEPS;
        }
      } else {
        if (bike->m_throttleHeld) {
          PoseTo(&m_poses[POSE_THROTTLE]);
        } else {
          PoseTo(&m_poses[POSE_IDLE]);
        }
      }
    }
    m_blendT += 40000 / gTimer.m_frameMs; // tuning: a pose's blend per frame
    if (m_blendT > ONE) {
      m_blendT = ONE;
    }
    switch (m_shiftSteps) {
    case 1:
    case 3:
      PoseTo(&m_poses[POSE_SHIFT]);
      break;
    case 2:
      PoseTo(&m_poses[POSE_SHIFT_MID]);
      break;
    }
    if (m_blendT == ONE) {
      m_model.SetPose(m_to);
    } else {
      m_blend.Blend(m_blendT, m_from, m_to);
      m_model.SetPose(&m_blend);
    }
  }
}

void Cockpit::Angles(SVector *angles, SVector *out, short *pitch) {
  int smoothed;

  angles->vx >>= 1;
  angles->vz >>= 1;
  if (angles->vz > 400) { // tuning: the roll's limit, the bike's halved
    angles->vz = 400;
  }
  if (angles->vz < -400) {
    angles->vz = -400;
  }
  out->vx = angles->vx;
  out->vy = angles->vy;
  out->vz = angles->vz = -angles->vz;
  angles->vz = angles->vz * 7 / 8;
  smoothed = *pitch;
  smoothed = (smoothed * 2 + angles->vx) / 3;
  *pitch = angles->vx = smoothed;
}

// A matrix turned about x by angle, times the transpose of bikeMatrix, into
// out
inline void Cockpit::Turn(int angle, Matrix *bikeMatrix, Matrix *turn,
                          Matrix *out) {
  SVector turnAngles;
  Matrix inverse;

  turnAngles.vy = 0;
  turnAngles.vz = 0;
  turnAngles.vx = angle;
  turn->Rotation(&turnAngles);
  turn->t[0] = turn->t[1] = turn->t[2] = 0;
  inverse.Inverse(bikeMatrix);
  turn->Mul(&inverse, out);
  inverse.Trans()->RotateGte((Vector3 *)out->t);
}

// The camera's offset turned by a matrix, moved by move and added to its
// position
inline void Cockpit::Offset(Matrix *out, Vector3 *move, Vector3 *pos) {
  Vector3 offset, eye;

  eye.vx = 0;
  eye.vy = m_eyeY;
  eye.vz = m_eyeZ;
  out->Rotate(&eye, &offset);
  offset += *move;
  *pos += offset;
}

void Cockpit::PlaceCamera(RaceEntry *entry, Camera *cam) {
  if (m_on) {
    CobjetMotoHumain *bike = entry->RiderBike();
    SVector angles;
    Matrix bikeMatrix, out;

    angles = bike->m_angles;
    Cockpit::Angles(&angles, &m_angles, &bike->m_cockpitPitch);
    bikeMatrix.RotationYXZ(&angles);
    {
      Matrix turn;

      Turn(m_pitch, &bikeMatrix, &turn, &out);
      *(out.Trans()) += *(turn.Trans());
    }
    cam->m_matrix = out;
    cam->m_matrix.t[0] = cam->m_matrix.t[1] = cam->m_matrix.t[2] = 0;
    cam->m_pos.Set(bike->m_pos);
    out.RotationYXZ(&m_angles);
    out.t[0] = out.t[1] = out.t[2] = 0;
    Offset(&out, out.Trans(), &cam->m_pos);
  }
}

/* The rider drawn: its three matrices set, its matrix from the bike's
 * turned by the view's angles, seen from cam, its colour by the race, and
 * drawn by the kind's pointer to member at half size. */
void Cockpit::Draw(RaceEntry *entry, Camera *cam) {
  if (m_on) {
    Anim *anim = &m_model;
    Matrix out, riderMatrix;
    Vector3 pos;
    Matrix view;
    Vector3 diff;
    Matrix id;

    *m_model.m_chans[CHAN_BAR].m_mat = m_mats[0];
    *m_model.m_chans[CHAN_REVS].m_mat = m_mats[1];
    *m_model.m_chans[7].m_mat = m_mats[2]; // channel 7: its use unknown
    {
      u16 grid = entry->m_grid;

      anim->m_clutAdd = grid & 7; // the grid place's palette, one of eight
    }
    riderMatrix = *entry->RiderBike()->m_matp;
    riderMatrix.RotationYXZ(&m_angles);
    {
      Matrix *scaled = &out;

      {
        Matrix *bikeMatrix = entry->RiderBike()->m_matp;
        long x = bikeMatrix->t[0], y = bikeMatrix->t[1], z = bikeMatrix->t[2];

        pos.vx = x;
        pos.vy = y;
        pos.vz = z;
        riderMatrix.t[0] = x;
        riderMatrix.t[1] = y;
        riderMatrix.t[2] = z;
      }
      view = cam->m_view;
      view.Mul(&riderMatrix, scaled);
      // chunk_38's VecDiff, the same code in CModuleMr3::BikeDraw
      {
        Vector3 *riderTrans = riderMatrix.Trans(), *viewTrans = view.Trans();
        long dx = riderTrans->vx, dy = riderTrans->vy, dz = riderTrans->vz;
        long viewX = viewTrans->vx, viewY = viewTrans->vy,
             viewZ = viewTrans->vz;
        dx -= viewX;
        dy -= viewY;
        dz -= viewZ;
        diff.vx = dx;
        diff.vy = dy;
        diff.vz = dz;
      }
      diff.RotateGte(scaled->Trans());
      // The scaling a row at a time through one int per column, each shifted in
      // place: the original's one register per column ($a2, $a3, $v1; group
      // D76)
      int col0, col1, col2;
      col0 = scaled->m[0][0];
      col1 = scaled->m[0][1];
      col2 = scaled->m[0][2];
      col0 <<= 2;
      col1 <<= 2;
      col2 <<= 2;
      scaled->m[0][0] = col0;
      scaled->m[0][1] = col1;
      scaled->m[0][2] = col2;
      col0 = scaled->m[1][0];
      col1 = scaled->m[1][1];
      col2 = scaled->m[1][2];
      col0 <<= 2;
      col1 <<= 2;
      col2 <<= 2;
      scaled->m[1][0] = col0;
      scaled->m[1][1] = col1;
      scaled->m[1][2] = col2;
      col0 = scaled->m[2][0];
      col1 = scaled->m[2][1];
      col2 = scaled->m[2][2];
      col0 <<= 2;
      col1 <<= 2;
      col2 <<= 2;
      scaled->m[2][0] = col0;
      scaled->m[2][1] = col1;
      scaled->m[2][2] = col2;
    }
    out.Trans()->MulFix(FIXED(4)); // with the rows' << 2
    id.Identity();
    anim->PoseMatrices(&id);
    // The model's colour by the ground, stored in each arm (jump2 merges the
    // stores at the join, ahead of the table's address): on a speed or
    // dragster track, surfaces 7 and 6 tint it (the surfaces' numbering
    // unnamed; CModuleMr3::BikeDraw has the same colours), else grey
    if ((unsigned int)(gRace->m_race->m_trackKind - Race::TRACK_SPEED) < 2) {
      int surface = (entry->RiderBike())->RearSurface() & COLL_SURFACE_MASK;

      switch (surface) {
      case CollFace::SURFACE_SHADED_LIGHT:
        m_model.m_color = RGB(0x7E, 0x79, 0x6A);
        break;
      case CollFace::SURFACE_SHADED:
        m_model.m_color = RGB(0x7C, 0x6A, 0x34);
        break;
      default:
        goto grey;
      }
    } else {
    grey:
      m_model.m_color = RGB(0x80, 0x80, 0x80);
    }
    gAnimDrawByKind[1] = &Anim::DrawKind1Lit;
    // The animation again, not anim: the copy the original makes in $s0
    Anim *model = &m_model;
    m_model.m_draw = gAnimDrawByKind[model->m_model->m_kind];
    EnvMap *envMap = &gEnvMap;
    // Through the plain symbol, as a struct's field: a field (not a scalar)
    // can't be moved above the pointer to member's stores, and a symbol other
    // than the sprite's alias keeps its own lui $at (through the alias it is a
    // %lo off the sprite's address)
    gEnvMap.m_index = 0x9E;
    gEnvMap.m_texture = (VrmTexture *)Vrm::s_table[158];
    envMap->m_model = &riderMatrix;
    envMap->SetMatrix();
    m_model.m_model->m_viewScale >>= 2;
    m_model.m_model->m_shift += 2;
    {
      Matrix *drawn = &out;

      (model->*model->m_draw)(drawn);
    }
    m_model.m_model->m_viewScale <<= 2;
    m_model.m_model->m_shift -= 2;
  }
}

/* What the view looks at, from its bike's state. */
void Cockpit::ResetPose(RaceEntry *entry) {
  if (m_on) {
    CobjetMotoHumain *bike = entry->RiderBike();
    int one;

    m_barAngle = bike->BarTurn();
    one = ONE;
    m_blendT = one;
    m_shiftSteps = 0;
    m_gear = entry->RiderBike()->m_gearShown;
    if (bike->m_braking) {
      m_to = &m_poses[POSE_BRAKE];
    } else {
      int noThrottle = !bike->m_throttleHeld;

      m_to = noThrottle ? &m_poses[POSE_IDLE] : &m_poses[POSE_THROTTLE];
      m_blendT = one;
    }
  }
}

void Cockpit::PoseTo(Pose *pose) {
  if (m_blendT == ONE) {
    if (m_to != pose) {
      m_from = m_to;
      m_to = pose;
      m_blendT = 0;
    }
    if (m_shiftSteps) {
      m_shiftSteps--;
    }
  }
}

// The bodies of the inlines called above: their copies end the file
#include "langimg/race.h"
#include "langimg/vecmath_late.h"
