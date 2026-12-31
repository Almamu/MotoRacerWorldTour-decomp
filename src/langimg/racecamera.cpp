#include "common.h"

/* A file of the race module's (docs/source_files.md): from
 * CModuleMr3::SetPlayerEntry (the old chunk_29's tail) to
 * CModuleMr3::CameraUpdate. Its data is 0x800C6518-0x800C66EC. */
#include "langimg/bike.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/cockpit.h"
#include "langimg/collision.h"
#include "langimg/controls.h"
#include "langimg/display.h"
#include "langimg/ease.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/loading.h"
#include "langimg/mr3.h"
#include "langimg/screen.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/trackcam.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <libgte.h>
#include <stdlib.h>

/* The game's code built with GCC 2.91.66: the race's cameras
 * (docs/matching/issue-31-langimg-chunk30.md). */

// What the code from CModuleMr3::SetPlayerEntry to CModuleMr3::CameraRearView
// (the old chunk_29's tail) declares

/* Classes on Cobjet and CName, their globals
 * (docs/matching/issue-30-langimg-chunk29.md) */

// collision.h's CamCollider::KeepClear's self (never read)
// A scale's four weights for each of its kinds, and its sizes

inline s8 *CModuleMr3::PlayerEntries() { return m_playerEntry; }

int CModuleMr3::SetPlayerEntry(int i, int entryIndex) {
  Display *display = gDisplayTable.GetDisplay(m_display);
  s8 *entrySlot = PlayerEntries() + i;
  RaceEntry *entry;

  if (*entrySlot != (s8)-1) {
    entry = &m_race->m_entries[*entrySlot];
    entry->m_index = -1;
    entry->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
  }
  *entrySlot = entryIndex;
  m_lastPlace[i] = -1;
  if (entryIndex >= 0) {
    Screen *screen;

    entry = &m_race->m_entries[entryIndex];
    screen = display->m_screens.Get(m_viewScreen[i]);
    if (screen && screen->m_used) {
      entry->m_index = i;
      entry->m_align = screen->m_align;
    } else {
      entry->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
    }
  } else {
    entry = 0;
  }
  if (entry) {
    if (entry->m_topSpeed != -1) {
      m_race->m_topSpeedTime[i] = 0;
    } else {
      m_race->m_topSpeedTime[i] = entry->m_topSpeed;
    }
    m_race->m_topSpeedShown[i] = -1;
    if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
      char numberText[2];

      numberText[0] = entryIndex + '1';
      numberText[1] = 0;
      // the feed's image kind 4 (0-4, s_messageLines; their meaning isn't
      // known), the last argument FeedAdd's
      Message(numberText, SECONDS(3), i, 4, 0xFFFF, 4);
    }
  }
  return 1;
}

void CModuleMr3::CamerasReset() {
  int i;

  for (i = PLAYER_COUNT - 1; i >= 0; i--) {
    CameraDefaults(i);
  }
  if (m_keptView != -1 && !m_replaying) {
    SetCameraView(0, m_keptView);
    m_keptView = -1;
  }
}

void CModuleMr3::SetCameraAngles(int i, int pitch, int yaw, int roll) {
  m_camPitch[i] = pitch;
  m_camYaw[i] = yaw;
  m_camRoll[i] = roll;
}

void CModuleMr3::SetCameraDistance(int i, int distance) {
  m_camDistance[i] = distance;
}

/* The player's choice stepped back (from VIEW_EYE, round to VIEW_LAST), unless
 * their bike is busy. */
void CModuleMr3::CameraPrevView(int i) {
  if (m_kind == KIND_MR3 && !m_replaying) {
    int entryIndex = m_playerEntry[i];
    Race *race = m_race;
    RaceEntry *entry = race->EntryAt(entryIndex);

    if (!entry->Crashed()) {
      Camera *camera = m_cameras[i];

      if (--camera->m_viewKind < Camera::VIEW_EYE) {
        camera->m_viewKind = Camera::VIEW_LAST;
      }
      SetCameraView(i, camera->m_viewKind);
    }
  }
}

void CModuleMr3::SetCameraView(int i, int requested) {
  Camera *camera = m_cameras[i];
  int entryIndex = m_playerEntry[i];
  Race *race = m_race;
  RaceEntry *entry = race->EntryAt(entryIndex);
  int view;

  if (requested >= Camera::VIEW_EYE) {
    view = Camera::VIEW_LAST;
    if (requested < Camera::VIEW_COUNT) {
      view = requested;
    }
  } else {
    view = Camera::VIEW_EYE;
  }
  camera->m_viewKind = view;
  switch (view) {
  case Camera::VIEW_COCKPIT:
    camera->m_height = FIXED(1.68);
    entry->m_cockpitView = view;
    entry->m_eyeView = 0;
    if (entry->m_cockpit && entry->m_cockpit->m_on &&
        m_race->m_settings->m_discipline != RaceSettings::DISCIPLINE_TRIAL &&
        m_race->m_settings->m_discipline !=
            RaceSettings::DISCIPLINE_FREESTYLE) {
      entry->m_cockpit->ResetPose(entry);
      break;
    }
    camera->m_viewKind = Camera::VIEW_EYE;
  case Camera::VIEW_EYE:
    camera->m_height = FIXED(1.68);
    entry->m_eyeView = 1;
    entry->m_cockpitView = 0;
    if (m_race->m_settings->m_discipline != RaceSettings::DISCIPLINE_TRIAL &&
        m_race->m_settings->m_discipline !=
            RaceSettings::DISCIPLINE_FREESTYLE) {
      break;
    }
    camera->m_viewKind = Camera::VIEW_LAST;
  default:
    SetCameraDistance(i, gCameraViewDistances[camera->m_viewKind]);
    camera->m_height = gCamViewHeights[camera->m_viewKind];
    entry->m_cockpitView = 0;
    entry->m_eyeView = 0;
    break;
  case Camera::VIEW_CHASE:
    SetCameraDistance(i, gCameraViewDistances[Camera::VIEW_CHASE]);
    camera->m_height = gCamViewHeights[Camera::VIEW_CHASE];
    entry->m_cockpitView = 0;
    entry->m_eyeView = 0;
    break;
  }
  {
    CobjetMotoHumain *bike = (CobjetMotoHumain *)entry->m_bike;

    if (bike->m_human) {
      bike->m_leanStepped = 0;
    }
  }
  // 652 is about 4096 / 2pi, as if m_camYaw were in radians (CameraAtPoint
  // takes it as the angle itself; it's 0 unless racesetup.cpp sets it)
  camera->m_yaw = m_camYaw[i] * 652;
  camera->m_offset.vz = -m_camDistance[i];
  m_camCut[i] = 1;
  if (entry->m_crashing) {
    u8 cockpitView = entry->m_cockpitView;
    u8 eyeView = entry->m_eyeView;

    entry->m_cockpitView = 0;
    entry->m_eyeView = 0;
    entry->m_cockpitViewSaved = cockpitView;
    entry->m_eyeViewSaved = eyeView;
  }
}

void CModuleMr3::CameraDefaults(int i) {
  Camera *camera = m_cameras[i];

  camera->Defaults();
  SetCameraDistance(i, gCameraViewDistances[camera->m_viewKind]);
  SetCameraAngles(i, m_race->m_settings->m_camPitch, 0, 0);
}

void CModuleMr3::CamerasUpdate() {
  int i;

  if (gDisplayTable.GetDisplay(m_display)) {
    for (i = 0; i < PLAYER_COUNT; i++) {
      m_playerFlags[i].b0 = 0;
      CameraUpdate(i);
    }
  }
}

/* The player's camera's mode from their bike: CAM_REAR when it looks back,
 * else by its view (CAM_COCKPIT, CAM_EYE or CAM_FOLLOW); CAM_BODY when it
 * isn't a player's. */
void CModuleMr3::CameraModeFromBike(int i, RaceEntry *entry) {
  if (entry->m_cockpitView) {
    if (entry->Kind() == RaceEntry::KIND_PLAYER && entry->m_controls &&
        entry->m_controls->m_rearView && !entry->Crashed()) {
      m_camMode[i] = CAM_REAR;
    } else {
      m_camMode[i] = CAM_COCKPIT;
    }
  } else if (entry->m_eyeView) {
    if (entry->Kind() == RaceEntry::KIND_PLAYER && entry->m_controls &&
        entry->m_controls->m_rearView && !entry->Crashed()) {
      m_camMode[i] = CAM_REAR;
    } else {
      m_camMode[i] = CAM_EYE;
    }
  } else if (entry->Kind() == RaceEntry::KIND_PLAYER) {
    if (entry->m_controls) {
      if (entry->m_controls->m_rearView && !entry->Crashed()) {
        m_camMode[i] = CAM_REAR;
      } else {
        m_camMode[i] = CAM_FOLLOW;
      }
    }
  } else {
    m_bodies[i] = entry->m_bike;
    m_camMode[i] = CAM_BODY;
  }
}

int CModuleMr3::CameraChooseMode(int i) {
  int shown = 1;
  int entryIndex = m_playerEntry[i];
  Race *race = m_race;
  RaceEntry *entry = race->EntryAt(entryIndex);
  Mr3ScriptStep *step;
  Cobjet *character;

  step = m_script->Current();
  if (i == 0 && (character = *m_chars) &&
      (m_race->m_kind == Race::STATE_INTRO ||
       (character->m_flags & Cobjet::FLAG_MOVED))) {
    m_camMode[0] = CAM_OBJECT;
  } else if (i == 0 &&
             (m_replaying || ((s_introDone || step) &&
                              !(m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
                              m_race->m_mode != Race::MODE_TRAINING_SHADOW))) {
    m_camMode[i] = CAM_TRACK;
  } else {
    // A workaround (the permuter): the last test in a do/while (0)
    do {
      if ((m_race->m_mode & Race::MODES_TWO_PLAYERS) || i == 0) {
        CameraModeFromBike(i, entry);
      } else {
        shown = 0;
      }
    } while (0);
  }
  return shown;
}

int CModuleMr3::CameraTrack(int i) {
  int found = 0;
  int entryIndex = m_playerEntry[i];
  Race *race = m_race;
  RaceEntry *entry = race->EntryAt(entryIndex);

  if (entry) {
    CobjetMotoHumain *bike = (CobjetMotoHumain *)entry->m_bike;

    if (bike) {
      Camera *camera = m_cameras[i];
      TrackCam *trackCam;
      Vector3 bikePos;

      if (race->m_sections.m_count) {
        int time = gTimer.m_runTime;

        trackCam = m_trackCams->AtPoint(this, time, entry, &race->m_sections);
      } else {
        int trickNumber = 0;

        bikePos = *(Vector3 *)bike->m_matp->t;
        if (entry->m_player.m_on &&
            entry->m_trick >= RaceEntry::FIRST_TRICK_TRACK) {
          trickNumber = entry->m_trick - RaceEntry::FIRST_TRICK_TRACK + 1;
        }
        trackCam = m_trackCams->Nearest(this, &bikePos, trickNumber);
      }
      if (trackCam) {
        bikePos = *(Vector3 *)bike->m_matp->t;
        trackCam->Update(camera, bike, entry, &bikePos, this);
        found = 1;
      }
      if (m_trackCam != trackCam) {
        m_camCut[i] = 1;
      }
      m_trackCam = trackCam;
      if (!found) {
        camera->m_matrix.Identity();
        camera->m_pos.SetAll(0);
        CameraModeFromBike(i, entry);
      }
    }
  }
  return found;
}

void CModuleMr3::CameraObject(int i) {
  Cobjet *object = m_chars[i];
  Camera *camera = m_cameras[i];
  Matrix *matrix = object->m_matp;
  CobjetCameraMotion *sceneCamera = 0;
  Vector3 pos;

  if (object->m_flags & Cobjet::FLAG_SCENE_CAMERA) {
    sceneCamera = (CobjetCameraMotion *)object;
  }
  if (sceneCamera && sceneCamera->m_target != -1) {
    int target = sceneCamera->m_target;
    CobjetList *objects = m_objects;
    void *targetObject = 0;

    if (target >= 0) {
      targetObject = objects->m_items[target];
    }
    {
      int x = matrix->t[0];
      int y = matrix->t[1];
      int z = matrix->t[2];

      pos.vx = x;
      pos.vy = y;
      pos.vz = z;
    }
    camera->m_pos.Set(pos);
    ((Cobjet *)targetObject)->GetPosition(&pos);
    camera->m_at.Set(pos);
    camera->LookAt(&pos);
  } else {
    camera->m_matrix = *matrix;
    camera->m_matrix.t[0] = camera->m_matrix.t[1] = camera->m_matrix.t[2] = 0;
    {
      int x = matrix->t[0];
      int y = matrix->t[1];
      int z = matrix->t[2];

      pos.vx = x;
      pos.vy = y;
      pos.vz = z;
    }
    camera->m_pos.Set(pos);
    if (object->m_flags & Cobjet::FLAG_BIKE) {
      gCamCollider.KeepClear(camera, ((CobjetMotoHumain *)object)->m_bodyColl);
    }
  }
}

// The player's view turned about y, then about x: yawTurn gets the first turn,
// out the product
inline void Camera::YawPitchView(Matrix *yawTurn, Matrix *out) {
  SVector yawAngles;
  Matrix pitchTurn;
  SVector pitchAngles;

  yawAngles.Set(0, m_yaw, 0);
  yawTurn->Rotation(&yawAngles);
  yawTurn->t[0] = yawTurn->t[1] = yawTurn->t[2] = 0;
  pitchAngles.Set(m_pitch, 0, 0);
  pitchTurn.Rotation(&pitchAngles);
  pitchTurn.t[0] = pitchTurn.t[1] = pitchTurn.t[2] = 0;
  yawTurn->Mul(&pitchTurn, out);
  ((Vector3 *)pitchTurn.t)->RotateGte((Vector3 *)out->t);
}

// The eye: the offset turned by turn and moved by trans, then aimed from at
static inline void EyeFrom(Matrix *turn, Vector3 *offset, Vector3 *trans,
                           Vector3 *at, Vector3 *eye) {
  Vector3 turned;

  turn->Rotate(offset, &turned);
  turned += *trans;
  eye->SetSum(*at, turned);
}

/* The player's view turned by the camera's two angles, its eye placed
 * from the camera's offset and the view aimed. */
void CModuleMr3::CameraAtPoint(int i) {
  Camera *camera = m_cameras[i];
  CModuleMr3 *self = this;
  Vector3 point;
  Matrix out;

  camera->m_pitch = self->m_camPitch[i];
  camera->m_yaw = self->m_camYaw[i];
  camera->m_offset.vz = -self->m_camDistance[i];
  point.Set(self->m_camPointX[i] << 2, self->m_camPointY[i] << 2,
            self->m_camPointZ[i] << 2);
  {
    Matrix yawTurn;

    camera->YawPitchView(&yawTurn, &out);
    *(out.Trans()) += *(yawTurn.Trans());
  }
  {
    Vector3 eye;
    Vector3 *eyeOut = &eye;

    EyeFrom(&out, &camera->m_offset, out.Trans(), &point, eyeOut);
    camera->m_pos.Set(eye);
  }
  camera->LookAt(&point);
}

extern char gNothingToTrackText[];

// in turned about y by the player's first angle into o1, then about x by
// the second into out, the translations carried along
inline void Camera::TurnByPlayerAngles(Matrix *in, Matrix *o1, Matrix *out) {
  Matrix yawTurn;
  SVector yawAngles;
  Matrix pitchTurn;
  SVector pitchAngles;

  yawAngles.Set(0, m_yaw, 0);
  yawTurn.Rotation(&yawAngles);
  yawTurn.t[0] = yawTurn.t[1] = yawTurn.t[2] = 0;
  in->Mul(&yawTurn, o1);
  ((Vector3 *)yawTurn.t)->RotateGte((Vector3 *)o1->t);
  *(o1->Trans()) += *(in->Trans());
  pitchAngles.Set(m_pitch, 0, 0);
  pitchTurn.Rotation(&pitchAngles);
  pitchTurn.t[0] = pitchTurn.t[1] = pitchTurn.t[2] = 0;
  o1->Mul(&pitchTurn, out);
  ((Vector3 *)pitchTurn.t)->RotateGte((Vector3 *)out->t);
  *(out->Trans()) += *(o1->Trans());
}

/* The player's view from the body they follow: its matrix turned by the
 * camera's two angles, the eye from the camera's offset, aimed at the
 * body raised by the view's height; with no body, a text box. */
void CModuleMr3::CameraBody(int i) {
  // The index shifted first, then added to the array's address: written
  // g->m_474 + i, GCC adds 0x474 to the shifted index.
  int offset = i << 2;
  u8 *bodies = (u8 *)m_bodies;
  MotoBase **body = (MotoBase **)(bodies + offset);

  if (*body) {
    CModuleMr3 *self = this;
    Camera *camera;
    Matrix heading;

    heading = (*body)->m_matp->RotationY();
    camera = m_cameras[i];
    camera->m_pitch = self->m_camPitch[i];
    camera->m_yaw = self->m_camYaw[i];
    camera->m_offset.vz = -self->m_camDistance[i];
    {
      Matrix view;

      {
        Matrix yawView;

        camera->TurnByPlayerAngles(&heading, &yawView, &view);
      }
      {
        Vector3 bodyPos, eye, turned, raise;
        Vector3 *eyeOut;

        {
          Matrix *bodyMatrix = (*body)->m_matp;
          int posX = bodyMatrix->t[0];
          int posY = bodyMatrix->t[1];
          int posZ = bodyMatrix->t[2];

          eyeOut = &eye;
          eye.Set(posX, posY, posZ);
          bodyPos.Set(posX, posY, posZ);
        }
        view.Apply(&camera->m_offset, view.Trans(), &turned);
        new (eyeOut) Vector3(turned + bodyPos);
        camera->m_pos.Set(eye);
        raise.Set(0, camera->m_height, 0);
        turned.SetSum(bodyPos, raise);
        eye.Set(turned);
        camera->m_at.Set(turned);
        camera->LookAt(eyeOut);
      }
    }
  } else {
    HudText *text = gHudVisibleList->AddText(
        m_hudScreen[i], gNothingToTrackText, 0x800000, 0x800000, 0xFFFF, 0);

    if (text) {
      text->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_MIDDLE;
    }
  }
}

// A rotation about y (its angle in a local of its own, so the call's
// argument is computed straight into $a1)
static inline void YawRotation(Matrix *r, int yaw) {
  SVector angles;

  angles.vx = 0;
  angles.vy = yaw;
  angles.vz = 0;
  r->Rotation(&angles);
}

// The matrix turned by half a turn about y into out (through
// MatRotationSV (0x8004FE58), the half turn in turn), its translation added to
// trans
static inline void HalfTurn(Matrix *in, long *trans, Matrix *out,
                            Matrix *turn) {
  YawRotation(turn, DEGREES(180));
  turn->t[0] = turn->t[1] = turn->t[2] = 0;
  in->Mul(turn, out);
  ((Vector3 *)turn->t)->RotateGte((Vector3 *)out->t);
  *((Vector3 *)out->t) += *((Vector3 *)trans);
}

void CModuleMr3::CameraRearView(int i) {
  int entryIndex = m_playerEntry[i];
  CobjetMotoHumain *bike = 0;
  RaceEntry *entry = m_race->EntryAt((s8)m_race->m_humanEntries[entryIndex]);

  if (entry && entry->m_bits.m_racing &&
      entry->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    bike = (CobjetMotoHumain *)entry->m_bike;
  }
  if (bike) {
    long unused[8] UNUSED;
    Matrix *bikeMatrix = bike->m_matp;
    int cosYaw, sinYaw;

    sinYaw = bikeMatrix->m[0][2];
    cosYaw = bikeMatrix->m[2][2];
    Camera *camera = m_cameras[i];
    int length = MathSqrt(sinYaw * sinYaw + cosYaw * cosYaw);

    if (length) {
      length = ONE * ONE / length;
    }
    sinYaw = sinYaw * length >> 12;
    cosYaw = cosYaw * length >> 12;
    camera->m_matrix.m[1][0] = 0;
    camera->m_matrix.m[0][1] = 0;
    camera->m_matrix.m[1][1] = ONE;
    camera->m_matrix.m[2][1] = 0;
    camera->m_matrix.m[1][2] = 0;
    camera->m_matrix.m[2][0] = -sinYaw;
    camera->m_matrix.m[0][2] = sinYaw;
    camera->m_matrix.m[0][0] = cosYaw;
    camera->m_matrix.m[2][2] = cosYaw;
    {
      Matrix out;
      Matrix turn;

      HalfTurn(&camera->m_matrix, camera->m_matrix.t, &out, &turn);
      camera->m_matrix = out;
    }
    camera->m_pos.Set(bike->m_pos);
    camera->m_matrix.t[0] = camera->m_matrix.t[1] = camera->m_matrix.t[2] = 0;
    {
      Vector3 raised, up;

      up.Set(0, FIXED(2), 0);
      camera->m_matrix.Rotate(&up, &raised);
      raised += *((Vector3 *)camera->m_matrix.t);
      camera->m_pos += raised;
    }
    camera->m_matrix.Invert();
  }
}

// The camera's matrix: the transpose of rotation, its translation cleared
static inline void CameraMatrixFromRotation(Camera *camera, Matrix *rotation) {
  Matrix inverse;

  inverse.Inverse(rotation);
  camera->m_matrix = inverse;
  camera->m_matrix.t[0] = camera->m_matrix.t[1] = camera->m_matrix.t[2] = 0;
}

// The offset (0, 0x1000, 0) turned by turn, moved by trans and added to pos
static inline void EyeOffsetAdd(Matrix *turn, Vector3 *trans, Vector3 *pos) {
  Vector3 turned, up;

  up.Set(0, FIXED(1), 0);
  turn->Rotate(&up, &turned);
  turned += *trans;
  *pos += turned;
}

void CModuleMr3::CameraEyeView(int i) {
  int entryIndex = m_playerEntry[i];
  CobjetMotoHumain *bike = 0;
  RaceEntry *entry = m_race->EntryAt(m_race->m_humanEntries[entryIndex]);
  Camera *camera;

  if (entry && entry->m_bits.m_racing &&
      entry->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    bike = entry->RiderBike();
  }
  camera = m_cameras[i];
  if (bike) {
    SVector angles, headAngles;
    Matrix rotation;

    angles = bike->m_angles;
    Cockpit::Angles(&angles, &headAngles, &bike->m_cockpitPitch);
    rotation.RotationYXZ(&angles);
    CameraMatrixFromRotation(camera, &rotation);
    camera->m_pos.Set(bike->m_pos);
    {
      Matrix headTurn;

      headTurn.RotationYXZ(&headAngles);
      headTurn.t[0] = headTurn.t[1] = headTurn.t[2] = 0;
      EyeOffsetAdd(&headTurn, (Vector3 *)headTurn.t, &camera->m_pos);
    }
  }
}

// m turned by the angles, with no translation. Called with a bare &swingTurn,
// so (with ApplyTrans) every use of the matrix's address is an inline's and is
// built fresh at each call (addiu $a0, $sp, 0xA0), as the original's; a direct
// call made it one pseudo kept in a saved register (D80b)
static inline void RotationNoTrans(Matrix *m, SVector *angles) {
  m->Rotation(angles);
  m->t[0] = m->t[1] = m->t[2] = 0;
}
// Matrix::Apply with the translation taken from m inside: &m->t is formed
// after Matrix::Rotate, just before VecAdd, as the original's (D80b)
static inline void ApplyTrans(Matrix *m, Vector3 *point, Vector3 *out) {
  m->Rotate(point, out);
  *out += *(m->Trans());
}
// out = (0x3000, 0, 0) turned by turn, plus its translation. Its ahead is an
// inline's frame (16 bytes, not a Vector3's 12), which makes the free stack
// space after this block 4 bytes bigger: lookAt's slot then leaves 0x90 free to
// the kind arms, the next block and the eye block, as the original's (D80b)
static inline void ForwardPoint(Matrix *turn, Vector3 *out) {
  Vector3 ahead;

  ahead.Set(FIXED(3), 0, 0);
  ApplyTrans(turn, &ahead, out);
}

// Matched in group D80b (76 aligned to 0): the eye block's matrix through
// one-call inlines (RotationNoTrans, ApplyTrans) so its address is built fresh
// at each call; the stack slots from 0x90 up the original's (ForwardPoint's
// inline frame, the kind arms' behind first, an unused SVector after
// swingTurn); pointer locals for the addresses the original keeps in saved
// registers, set in its order; the m_placed block's do around VecMulToK
// dropped, so the copy before it is scheduled into its arguments. Group D80 (81
// -> 76 aligned): the two clamps' tails kept apart (KEEP_LIVE), as the
// original's. Group D71c (85 -> 81 aligned): the chain's non-kind-0 arms share
// one load of camera->m_slopeDist (a goto past it from the kind 0 arms), and
// sharedScreen's 0 set ahead of the m_placed block. Group D71 (238 -> 163
// aligned): every saved register now the original's (camera $s5, bike $s2,
// clearPush $s3, accel $s4, i/distance/eyePos $s6, lookOffset $s7, entry $fp,
// chase spilled): the camera pointers one pseudo each over both blocks, and
// block-local pointers where the original's addresses sit in saved registers
// ahead of a call. Group D71b (163
// -> 93): the frame's last spill (sharedScreen) and the constant 3's $s3. Group
// D71b, second pass (93 -> 85): sharedScreen's store in the original's place.
// Group D41 (257 -> 238 aligned): the matrix's translation read into three
// locals at its offsets (the original's lw $t0, 0x1C($v0)), not through
// Vector3::Set's pointer; that pseudo in $t0 moves every reload register of the
// function up by one, as the original's.

/* The camera that rides on the bike: its height eased by the bike's speed and
 * slope, the eye behind and above the bike's heading, turned about the bike
 * by the camera's angle, and kept out of the scenery. */
// Group X2: three copies' sources passed through block-local pointers, o
// declared CModuleMr3 *const (291 -> 258 aligned); `sharedScreen = 0` in no do
// (group X4, 257). The operators (#1517): the chase, spin and clearing sums as
// nested expressions; where the original rebuilds the operands' addresses, the
// result built with placement new (an inline Set* keeps them in registers).
void CModuleMr3::CameraFollow(int i) {
  // The bike's index read first: the original loads it before m_race (D80b)
  int entryIndex = m_playerEntry[i];
  CobjetMotoHumain *bike = 0;
  RaceEntry *humanEntry = m_race->EntryAt(m_race->m_humanEntries[entryIndex]);
  CobjetMotoHumain *followed;
  RaceEntry *entry;

  if (humanEntry && humanEntry->m_bits.m_racing &&
      humanEntry->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    bike = humanEntry->RiderBike();
  }
  followed = bike;
  entry = m_race->EntryAt(m_playerEntry[i]);
  if (bike) {
    Camera *camera = m_cameras[i];

    if (!m_paused) {
      Matrix heading = bike->m_matp->RotationY();
      int onGround;
      // the motor's kind (Motor::m_kind, 0-3: no names for them yet; 3 keeps
      // its gear top speed, bike.cpp, and gets the nearest, lowest view here)
      int motorKind;
      int speed;
      int accel;
      Vector3 pos;
      Vector3 forward;
      int trialReplay;
      int sharedScreen;
      int slopeStep;
      int distance;
      // The camera's pointers, each set in the m_placed block and again later:
      // as one pseudo each they are global, not that block's locals (which took
      // $s1-$s4 and kept bike off them), and their spill and registers are the
      // original's (group D71)
      Vector3 *lookOffset;
      Vector3 *chase;
      Vector3 *clearPush;

      onGround = bike->m_onGround;
      motorKind = bike->m_motorKind;
      speed = bike->m_moveSpeed;
      accel = bike->m_accel;
      pos = bike->m_pos;
      forward = bike->m_forwardAxis;
      camera->m_yaw = m_camYaw[i];
      if (camera->m_swingState == Camera::SWING_NONE && bike->m_leanStepped) {
        camera->m_swingState = Camera::SWING_LEAN;
      } else if (camera->m_swingState == Camera::SWING_LEAN &&
                 !bike->m_leanStepped) {
        camera->m_swingState = Camera::SWING_RETURN;
      }
      if ((camera->m_swingState == Camera::SWING_NONE ||
           camera->m_swingState == Camera::SWING_RETURN) &&
          bike->m_sideLook) {
        camera->m_swingState = Camera::SWING_SIDE_LOOK;
      } else if (camera->m_swingState == Camera::SWING_SIDE_LOOK &&
                 !bike->m_sideLook) {
        camera->m_swingState = Camera::SWING_RETURN;
      }
      trialReplay = 0;
      if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_TRIAL) {
        trialReplay = m_replaying != 0;
      }
      if (trialReplay) {
        // (DEGREES truncates as the original's 0x199 and 0x2AA; the lead,
        // 0x88, is no short decimal of ONE)
        camera->m_swing.m_target =
            speed >= METRES_PER_SECOND(3) ? DEGREES(36) : DEGREES(60);
        camera->m_swing.m_rate = FIXED(0.16);
        camera->m_swing.m_lead = 0x88;

        camera->m_swing.Step(gTimer.m_frameMs);
      } else {
        switch (camera->m_swingState) {
        case Camera::SWING_SIDE_LOOK:
          camera->m_swing.m_target = bike->m_sideLook;
          camera->m_swing.m_rate = FIXED(0.24);
          camera->m_swing.m_lead = FIXED(0.05);
          camera->m_swing.Step(gTimer.m_frameMs);
          break;
        case Camera::SWING_LEAN:
          camera->m_swing.m_target = bike->m_cheatLean;
          camera->m_swing.m_rate = FIXED(0.28);
          camera->m_swing.m_lead = FIXED(0.125);
          camera->m_swing.Step(gTimer.m_frameMs);
          break;
        case Camera::SWING_RETURN:
          camera->m_swing.m_target = 0;
          camera->m_swing.m_rate = FIXED(0.16);
          camera->m_swing.m_lead = FIXED(0.05);
          camera->m_swing.Step(gTimer.m_frameMs);
          if (abs(camera->m_swing.m_value) < 8) {
            camera->m_swing.Reset(0);
            camera->m_swingState = Camera::SWING_NONE;
          }
          break;
        case Camera::SWING_TRICK:
          camera->m_swing.m_target = DEGREES(90);
          camera->m_swing.m_rate = FIXED(0.27);
          camera->m_swing.m_lead = FIXED(0.5);
          camera->m_swing.Step(gTimer.m_frameMs);
          if (onGround || camera->m_swing.m_value >= camera->m_swing.m_target) {
            camera->m_swingState = Camera::SWING_TRICK_BACK;
          }
          break;
        case Camera::SWING_TRICK_BACK:
          camera->m_swing.m_target = 0;
          camera->m_swing.m_rate = FIXED(0.16);
          camera->m_swing.m_lead = FIXED(0.0625);
          camera->m_swing.Step(gTimer.m_frameMs);
          if (camera->m_swing.m_value < 8) {
            camera->m_swing.Reset(0);
            camera->m_swingState = Camera::SWING_NONE;
          }
          break;
        case Camera::SWING_WON:
          camera->m_swing.m_target = DEGREES(360);
          camera->m_swing.m_rate = FIXED(0.1);
          camera->m_swing.m_lead = FIXED(0.0625);
          camera->m_swing.Step(gTimer.m_frameMs);
          if (camera->m_swing.m_value >= DEGREES(360)) {
            camera->m_swing.Reset(0);
            camera->m_swingState = Camera::SWING_NONE;
          }
          break;
        }
      }
      if (bike->m_crashed || entry->m_crashAsk || entry->m_crashing) {
        if (!entry->m_crashPosKept) {
          Matrix crashTurn = bike->m_matp->RotationY();
          Vector3 ahead;

          crashTurn.t[0] = 0;
          crashTurn.t[1] = 0;
          crashTurn.t[2] = 0;
          {
            Vector3 forwardPoint;
            Vector3 *aheadOut = &ahead;

            ForwardPoint(&crashTurn, &forwardPoint);
            aheadOut->SetSum(forwardPoint, bike->m_pos);
          }
          pos.Set(ahead);
          pos.Set(bike->m_pos);
          entry->m_crashPos.Set(pos);
          entry->m_crashPosKept = 1;
        } else {
          Vector3 midpoint, sum, bikeAt;
          Vector3 *midpointOut;

          {
            Matrix *bikeMatrix = bike->m_matp;
            int x = bikeMatrix->t[0];
            int y = bikeMatrix->t[1];
            int z = bikeMatrix->t[2];

            bikeAt.vx = x;
            bikeAt.vy = y;
            bikeAt.vz = z;
          }
          midpointOut = &midpoint;
          sum.SetSum(entry->m_crashPos, bikeAt);
          midpointOut->SetShr(sum, 1);
          pos.Set(midpoint);
        }
      } else {
        entry->m_crashPosKept = 0;
      }
      // sharedScreen's 0 ahead of the m_placed block (the original stores it
      // after): with the chain's shared load below, its life is shorter, and
      // set here it still ranks under distance and spills (0x13C), distance
      // taking $s6 (group D71c)
      if (bike->m_placed) {
        Vector3 look, behind, front, raise;
        Vector3 *lookOut = &look;

        front.Set(0, 0, FIXED(0.75));
        ApplyTrans(&heading, &front, &behind);
        raise.Set(0, camera->m_height, 0);
        new (lookOut) Vector3(behind + raise);
        lookOffset = &camera->m_lookOffset;
        chase = &camera->m_chase;
        clearPush = &camera->m_clearPush;
        lookOffset->Set(look);
        behind.SetMul(10, forward);
        lookOut->SetDiff(pos, behind);
        chase->Set(look);
        clearPush->vx = clearPush->vy = clearPush->vz = 0;
        camera->m_slopeDist = 0;
        bike->m_placed = 0;
        lookOffset->Set(0, 0, 0);
        camera->m_swingState = Camera::SWING_NONE;
        camera->m_swing.Reset(0);
        m_camCut[i] = 1;
        // The chase raised on tracks 3 and 10 (indices into the data file's
        // track list) and in championships and trials (tuning)
        if (!entry->m_playerIndex && gGameState.m_track == 3 &&
            (m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
            !gGameState.m_settings.m_splitMode) {
          camera->m_chase.vy += FIXED(1.2);
        }
        if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
          if (gGameState.m_track == 10) {
            camera->m_chase.vy += FIXED(1.4);
          } else {
            camera->m_chase.vy += FIXED(0.6);
          }
        }
        if (gGameState.m_mode == GameState::MODE_TRIAL) {
          camera->m_chase.vy += FIXED(1.6);
        }
      }
      sharedScreen = 0;
      {
        Vector3 prev;
        Vector3 travel;
        Vector3 step;
        Vector3 lookAt;
        Vector3 *eyePos;

        // Set again (the m_placed block sets them first): one pseudo each over
        // both blocks, as the original's (lookOffset in $s7 in both, chase
        // spilled to one slot). camera->m_slopeDist for the step: read by the
        // kind 0 arms, or once in the block the other arms share (group D71c)
        int slopeDist;

        lookOffset = &camera->m_lookOffset;
        prev = *lookOffset;
        chase = &camera->m_chase;

        if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
          sharedScreen = !gGameState.m_settings.m_splitMode;
        }
        // slopeStep = 50 in its own arm, not set ahead: each arm a block of its
        // own that PRE can put camera->m_slopeDist's load in (the original's lw
        // $a2 before the sharedScreen test), and the kind 0 arms' read hoisted
        // into slopeDist (the original's load before blez)
        if (!onGround) {
          slopeStep = 50;
        } else if (speed <= METRES_PER_SECOND(1)) {
          slopeStep = -30;
        } else if (motorKind == 1) {
          slopeStep = accel * 80 / ONE;
          // D80: the clamp into a temporary kept live before the copy back into
          // slopeStep, here and in the next arm: jump2 cross-jumps the two
          // arms' identical tails (the clamp's join, `a1 = v1`, the jump) into
          // one, the original keeps both. The empty asms (on different lines)
          // differ, so the tails no longer match
          {
            int clamped = CLAMP(slopeStep, -150, 200);

            KEEP_LIVE(clamped);
            slopeStep = clamped;
          }
        } else if (motorKind != 0) {
          slopeStep = accel * 160 / ONE;
          {
            int clamped = CLAMP(slopeStep, -100, 200);

            KEEP_LIVE(clamped);
            slopeStep = clamped;
          }
        } else {
          slopeDist = camera->m_slopeDist;

          if (accel > 0) {
            int limit;

            slopeStep = accel * 24 / ONE;
            limit = 300 - slopeDist * 200 / ONE;
            if (limit < slopeStep) {
              slopeStep = limit;
            }
          } else {
            int limit;

            slopeStep = accel / 512;
            limit = -(slopeDist * 300 / ONE + 100);
            if (slopeStep < limit) {
              slopeStep = limit;
            }
          }
          goto limit;
        }
        // One load for the other arms, which all jump here (the original's
        // block before the sharedScreen test); the kind 0 arms jump past it
        // (group D71c)
        slopeDist = camera->m_slopeDist;
      limit:
        if (sharedScreen) {
          slopeStep /= 4;
        }
        camera->m_slopeDist = slopeDist + slopeStep;
        camera->m_slopeDist = CLAMP(camera->m_slopeDist, 0, ONE);
        distance = camera->m_slopeDist - camera->m_offset.vz;
        travel = followed->m_baseVelocity;
        step.SetMul(8, forward);
        travel += step;
        travel.vy = 0;
        travel.Normalize();
        {
          int chaseDistance;
          int speedDivisor;
          int scale;

          if (motorKind == 1) {
            chaseDistance = distance + FIXED(1);
            speedDivisor = 50;
          } else if (motorKind == 2) {
            chaseDistance = distance;
            speedDivisor = 30;
          } else if (motorKind == 3) {
            chaseDistance = distance;
            speedDivisor = 30;
          } else {
            chaseDistance = distance + FIXED(1);
            speedDivisor = 60;
          }
          scale = abs(bike->m_forwardSpeed) / speedDivisor;
          if (scale > ONE) {
            scale = ONE;
          }
          chaseDistance = chaseDistance * scale / ONE;
          scale = FIXED(1.25);
          if (motorKind == 3) {
            scale = FIXED(0.25);
          }
          {
            // lookAt as the product's temporary (the original's 0x80), its
            // address and step's in saved registers set before the call ($s1,
            // $s0): the constant 3 after them takes $s3, as the original's
            // (group D71b)
            Vector3 *productOut = &lookAt;
            Vector3 *stepOut = &step;

            productOut->SetMul(chaseDistance + scale, travel);
            stepOut->SetDiv(*productOut, ONE);
          }
        }
        if (sharedScreen) {
          step.vy += camera->m_height * 2 / 3;
        } else if (motorKind == 3) {
          step.vy += camera->m_height * 3 / 4;
        } else {
          step.vy += camera->m_height;
        }
        if (bike->m_spinTime) {
          int spinFraction = bike->m_spinTime * ONE / SECONDS(1);

          new (&lookAt) Vector3(spinFraction * *lookOffset / ONE +
                                (ONE - spinFraction) * step / ONE);
          // The copies into m_lookOffset through camera, not the pointer: the
          // original's first word is stored off camera (sw $v0, 0x110($s5)),
          // and lookOffset has the fewer references that put it after eyePos
          // ($s7, eyePos $s6)
          camera->m_lookOffset.Set(lookAt);
        } else {
          camera->m_lookOffset.Set(step);
        }
        step.SetDiff(pos, *chase);
        if (motorKind == 0) {
          if (step.vy > 0) {
            step.vy = 0;
          }
        } else if (motorKind == 3) {
          if ((m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
              !gGameState.m_settings.m_splitMode) {
            if (step.vy > 0) {
              step.vy = step.vy * 3 / 4;
            }
          } else if (step.vy > 0) {
            step.vy = step.vy * 15 / 16;
          }
        } else if ((m_race->m_mode & Race::MODES_TWO_PLAYERS) &&
                   !gGameState.m_settings.m_splitMode) {
          if (step.vy > 0 || !onGround) {
            step.vy = step.vy * 3 / 4;
          }
        } else if (step.vy > 0) {
          step.vy = step.vy * 31 / 32;
        }
        if (step.vy < -16000) {
          step.vy = step.vy * 63 / 64;
        }
        step.SetLength(12);
        if (motorKind) {
          new (&lookAt) Vector3(pos - 18000 * step / ONE);
          camera->m_chase.Set(lookAt);
        } else {
          new (&lookAt) Vector3(pos - 35000 * step / ONE);
          camera->m_chase.Set(lookAt);
        }
        new (&lookAt) Vector3(distance * step / ONE);
        step.Set(lookAt);
        new (&lookAt) Vector3(pos - step);
        eyePos = &camera->m_pos;
        eyePos->Set(lookAt);
        camera->m_pos.vy += FIXED(0.2);
        if (entry->m_crashing) {
          lookAt.SetDiv(prev, 2);
          camera->m_lookOffset.Set(lookAt);
        }
        lookAt.SetSum(pos, *lookOffset);
        camera->m_pos.vy += camera->m_height;
        if (camera->m_yaw || camera->m_swing.m_value) {
          Vector3 eyeOffset = *eyePos - pos;
          Matrix swingTurn;
          // Unused: it takes the 8 bytes left after swingTurn (0xC0), so
          // swingAngles is a new slot at 0xE0 and eye at 0xE8, as the
          // original's (D80b)
          SVector unused UNUSED;
          SVector swingAngles;
          Vector3 eye;
          Vector3 turned;
          Vector3 swungLookAt;
          Vector3 turnedBack;
          // eye's and swungLookAt's addresses set before the call ahead of
          // their use, in the original's saved registers ($s1 both)
          Vector3 *eyeOut;
          Vector3 *swungLookAtOut;

          swingAngles.Set(0, camera->m_yaw + camera->m_swing.m_value, 0);
          RotationNoTrans(&swingTurn, &swingAngles);
          eyeOut = &eye;
          ApplyTrans(&swingTurn, &eyeOffset, &turned);
          new (eyeOut) Vector3(pos + turned);
          turned.SetDiff(pos, lookAt);
          swungLookAtOut = &swungLookAt;
          ApplyTrans(&swingTurn, &turned, &turnedBack);
          swungLookAtOut->SetDiff(pos, turnedBack);
          lookAt.Set(swungLookAt);
          eyePos->Set(eye);
        }
        camera->m_at.Set(lookAt);
        if (entry->m_crashing) {
          lookAt.Set(entry->m_crash.m_riderPos);
        }
        if (motorKind != 3) {
          clearPush = &camera->m_clearPush;
          if (entry->m_crashing) {
            // the crashed rider's ground: a CollPos's layout
            gCamCollider.KeepClear(camera, (CollPos *)&entry->m_crash.m_ground);
            clearPush->vx = clearPush->vy = clearPush->vz = 0;
          } else {
            Vector3 eyeBefore;

            *chase += *clearPush;
            eyeBefore = camera->m_pos;
            if (gCamCollider.KeepClear(camera,
                                       entry->RiderBike()->m_bodyColl)) {
              Vector3 pushed = *eyePos - eyeBefore;
              Vector3 push;

              pushed.vx = CLAMP(pushed.vx, -FIXED(0.5), FIXED(0.5));
              pushed.vy = CLAMP(pushed.vy, -FIXED(0.5), FIXED(0.5));
              pushed.vz = CLAMP(pushed.vz, -FIXED(0.5), FIXED(0.5));
              new (&push) Vector3((15 * *clearPush + pushed) / 16);
              camera->m_clearPush.Set(push);
            } else {
              clearPush->Set(15 * *clearPush / 16);
            }
            *chase += *clearPush;
          }
        }
        camera->LookAt(&lookAt);
      }
    }
    camera->m_offset.vz = -m_camDistance[i];
  }
}

// Written in the shape of chunk_29's CModuleMr3::CameraBody (both turns in one
// inline, the eye through Matrix::Apply), its calls in the original's order.
// in turned about y by the camera's first angle into o1, then about x by the
// second into out, the translations carried along
inline void Camera::TurnByAngles(Matrix *in, Matrix *o1, Matrix *out) {
  Matrix yawTurn;
  SVector yawAngles;
  Matrix pitchTurn;
  SVector pitchAngles;

  yawAngles.Set(0, m_yaw, 0);
  yawTurn.Rotation(&yawAngles);
  yawTurn.t[0] = yawTurn.t[1] = yawTurn.t[2] = 0;
  in->Mul(&yawTurn, o1);
  ((Vector3 *)yawTurn.t)->RotateGte((Vector3 *)o1->t);
  *(o1->Trans()) += *(in->Trans());
  pitchAngles.Set(m_pitch, 0, 0);
  pitchTurn.Rotation(&pitchAngles);
  pitchTurn.t[0] = pitchTurn.t[1] = pitchTurn.t[2] = 0;
  o1->Mul(&pitchTurn, out);
  ((Vector3 *)pitchTurn.t)->RotateGte((Vector3 *)out->t);
  *(out->Trans()) += *(o1->Trans());
}

/* The camera that follows a bike from behind: the bike's matrix turned by
 * the camera's two angles, the eye from its offset, eased towards it and
 * kept at its distance, then aimed above the bike. */
// Group X2: Matrix::RotationY by value, its result copied into heading (112 ->
// 111 aligned). Group D26: the frame. The original's slots (0x130 bytes) put
// bikePos, lastPos and look at 0x30-0x50 below out, then yawView at 0x80, then
// ahead and eye at 0x80/0x90 (declared after yawView's block, which frees its
// slot) and turned, step, moved above them; headingY's block reuses turned's.
// The vector copies are Vector3::Set's three loads (a struct copy goes through
// $t registers), and the second turn's Matrix::Rotate/VecAdd are written out
// (through Matrix::Apply, headingY.Trans() was computed before the call and
// kept in a saved register). 111 to 6 aligned with the workaround on &step
// below. Group D26b: matches with o declared CModuleMr3 *const (the tail's copy
// of o + i * 4 into $s7 scheduled into the load's delay slot, and &eye set in
// the first Matrix::Rotate's delay slot) and the workaround on &eye and the
// height local below.
void CModuleMr3::CameraChase(int i) {
  int entryIndex = m_playerEntry[i];
  CobjetMotoHumain *bike = 0;
  RaceEntry *entry = m_race->EntryAt(m_race->m_humanEntries[entryIndex]);

  if (entry && entry->m_bits.m_racing &&
      entry->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    bike = entry->RiderBike();
  }
  if (bike) {
    Camera *camera = m_cameras[i];
    Matrix heading;
    Vector3 *bikeAt;
    Vector3 *lastAt;

    heading = bike->m_matp->RotationY();
    {
      Vector3 bikePos, lastPos, look;
      Matrix out;

      bikePos = bike->m_pos;
      lastPos = camera->m_pos;
      bikeAt = &bikePos;
      lastAt = &lastPos;
      {
        Matrix yawView;

        camera->TurnByAngles(&heading, &yawView, &out);
      }
      Vector3 ahead, eye;
      {
        Vector3 turned, step;

        // A workaround: &eye through a pointer set before the turn, so it's
        // computed before Matrix::Rotate's call, in its delay slot (with o
        // const, 2 aligned without it).
        Vector3 *eyeOut = &eye;
        out.Apply(&camera->m_offset, out.Trans(), &turned);
        new (eyeOut) Vector3(turned + *bikeAt);
        // &step through a pointer set before the copy: the original computes it
        // before VecSubTo (8 to 6 aligned).
        Vector3 *stepOut = &step;

        camera->m_pos.Set(eye);
        Vector3 moved = camera->m_pos - *lastAt;
        stepOut->SetDiv(moved, camera->m_followRate);
        turned.SetMul(camera->m_followGain, *stepOut);
        eye.SetSum(*lastAt, turned);
        camera->m_pos.Set(eye);
        eye.SetDiff(camera->m_pos, *bikeAt);
        eye.Normalize();
        eye *= -camera->m_offset.vz;
        eye >>= 12;
        camera->m_pos.vx = bikeAt->vx + eye.vx;
        camera->m_pos.vz = bikePos.vz + eye.vz;
      }
      {
        Matrix headingY = heading.RotationY();
        Vector3 sum, forwardOffset, raise;

        forwardOffset.Set(0, 0, FIXED(2));
        headingY.Rotate(&forwardOffset, &sum);
        sum += *(headingY.Trans());
        ahead.Set(sum);
        int height = camera->m_height;
        raise.Set(0, height, 0);
        new (&forwardOffset) Vector3(*bikeAt + raise);
        sum.SetSum(forwardOffset, ahead);
        look.Set(sum);
        Vector3 toLook = look - camera->m_at;
        raise.SetMul(2, toLook);
        forwardOffset.SetDiv(raise, 3);
        sum.SetSum(camera->m_at, forwardOffset);
        look.Set(sum);
        camera->m_at.Set(look);
        camera->LookAt(&look);
      }
    }
    camera->m_pitch = m_camPitch[i];
    camera->m_yaw = m_camYaw[i];
    camera->m_offset.vz = -m_camDistance[i];
  }
}

// A turn about z by an angle (4.12), from the sine table
static inline void SetRotZ(Matrix *m, int angle) {
  int cosine = rcossin_tbl[angle & 0xFFF][1];
  int sine = rcossin_tbl[angle & 0xFFF][0];

  m->m[2][2] = ONE;
  m->m[2][0] = 0;
  m->m[0][2] = 0;
  m->m[2][1] = 0;
  m->m[1][2] = 0;
  m->m[1][1] = cosine;
  m->m[0][0] = cosine;
  m->m[0][1] = -sine;
  m->m[1][0] = sine;
}

// A turn about y by an angle (4.12), from the sine table
static inline void SetRotY(Matrix *m, int angle) {
  int cosine = rcossin_tbl[angle & 0xFFF][1];
  int sine = rcossin_tbl[angle & 0xFFF][0];

  m->m[1][1] = ONE;
  m->m[1][0] = 0;
  m->m[0][1] = 0;
  m->m[2][1] = 0;
  m->m[1][2] = 0;
  m->m[0][2] = sine;
  m->m[2][2] = cosine;
  m->m[0][0] = cosine;
  m->m[2][0] = -sine;
}

inline void Camera::MoveBy(Matrix *out, Matrix *turn) {
  ((Vector3 *)m_matrix.t)->RotateGte((Vector3 *)out->t);
  *((Vector3 *)out->t) += *((Vector3 *)turn->t);
}

void CModuleMr3::CameraPath(int i) {
  int entryIndex = m_playerEntry[i];
  CobjetMotoHumain *bike = 0;
  RaceEntry *entry = m_race->EntryAt(m_race->m_humanEntries[entryIndex]);

  if (entry && entry->m_bits.m_racing &&
      entry->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
    bike = entry->RiderBike();
  }
  if (bike) {
    TrackCam *trackCam = m_trackCam;

    if (trackCam) {
      union {
        Vector3 v;
        SVector a;
      } u;
      Matrix rollTurn, out;
      Camera *camera = m_cameras[i];
      int yawMin = trackCam->m_yawMin;
      int yawSpan = trackCam->m_yawMax - yawMin;
      int roll, lens;

      u.v = trackCam->m_pos;
      camera->m_pos.Set(u.v);
      u.a.SetYaw(trackCam->m_yaw);
      SetRotY(&camera->m_matrix, u.a.vy);
      if (!yawSpan) {
        roll = trackCam->m_rollMax;
      } else {
        roll = (trackCam->m_rollMax - trackCam->m_rollMin) * (u.a.vy - yawMin) /
                   yawSpan +
               trackCam->m_rollMin;
      }
      SetRotZ(&rollTurn, roll);
      rollTurn.Mul(&camera->m_matrix, &out);
      camera->MoveBy(&out, &rollTurn);
      camera->m_matrix = out;
      lens = trackCam->m_lensMax;
      if (lens < 100) {
        lens = 100;
      }
      gFrustum.SetView(gFrustum.m_far, lens, 0x800, 0);
      m_frustums[0].SetView(gFrustum.m_far, lens, 0x800, 0);
    }
  }
}

// The fog set on the world's and the player's view frustums
inline void CModuleMr3::SetFogViews(int i, int far, int viewAngle) {
  gFrustum.SetView(far, viewAngle, 0x800, 0);
  m_frustums[i].SetView(far, viewAngle, 0x800, 0);
}

/* Each camera by its mode: the fog set and the mode's own update, then the
 * speed's vectors. */
void CModuleMr3::CameraUpdate(int i) {
  Camera *camera = m_cameras[i];
  int lastMode = m_camMode[i];

  m_playerFlags[i].b0 = CameraChooseMode(i);
  if (m_playerFlags[i].b0) {
    int far, viewAngle;

    camera->m_lastPos.Set(camera->m_pos);
    // the settings' field of view, in degrees, by the screens' layout
    viewAngle = DEGREES(
        m_race->m_settings->m_viewFov[gDisplayTable.GetDisplay(m_display)
                                          ->m_screens.m_layout]);
    far = gFrustum.m_far;
  again:
    switch (m_camMode[i]) {
    case CAM_FOLLOW:
      if (m_paused) {
        break;
      }
      SetFogViews(i, far, viewAngle);
      CameraFollow(i);
      break;
    case CAM_COCKPIT:
      if (m_paused) {
        break;
      }
      {
        RaceEntry *entry = m_race->EntryAt(m_playerEntry[i]);

        ((Cockpit *)entry->m_cockpit)->PlaceCamera(entry, (Camera *)camera);
      }
      break;
    case CAM_EYE:
      if (m_paused) {
        break;
      }
      SetFogViews(i, far, viewAngle);
      CameraEyeView(i);
      break;
    case CAM_TRACK:
      if (m_paused) {
        break;
      }
      if (!CameraTrack(i)) {
        goto again;
      }
      break;
    case CAM_OBJECT:
      if (!m_chars[i]) {
        break;
      }
      SetFogViews(i, far, viewAngle);
      CameraObject(i);
      break;
    case CAM_POINT:
      SetFogViews(i, far, viewAngle);
      CameraAtPoint(i);
      break;
    case CAM_BODY:
      SetFogViews(i, far, viewAngle);
      CameraBody(i);
      break;
    case CAM_REAR:
      SetFogViews(i, far, viewAngle);
      CameraRearView(i);
      break;
    case CAM_CHASE:
      if (m_paused) {
        break;
      }
      SetFogViews(i, far, viewAngle);
      CameraChase(i);
      break;
    case CAM_PATH:
      SetFogViews(i, far, viewAngle);
      CameraPath(i);
      break;
    }
    {
      int frameRate = gTimer.m_frameRate;
      Vector3 step =
          (camera->m_pos - camera->m_lastPos) * (frameRate >> 6) >> 6;
      int stepLength = step.ExactLength();
      if (m_camCut[i] || lastMode != m_camMode[i] || stepLength > FIXED(200)) {
        camera->m_lastPos.Set(camera->m_pos);
        if (m_camCut[i] > 0) {
          m_camCut[i]--;
        }
      } else {
        camera->m_speed.Set(step);
      }
    }
  }
}

/* The data between chunk_29's vtables, the end of its file, and chunk_31's
 * (0x800C6518): the chase views' distances and heights by view kind
 * (Camera::VIEW_*: 0 for the eye's and the cockpit's; seven, one more than
 * the views), by track kind and one or two players (racesetup.cpp picks them;
 * tuning data), and a message
 * chunk_29 reads. This file's, the only one linked between them? */
int gCamCrossDist[7] = {0, 0, 8000, 11000, 14000, 16000, 14000};
int gCamCrossHeights[7] = {0, 0, 5500, 6000, 6500, 6500, 6500};
int gCamSpeedDist[7] = {0, 0, 8000, 11000, 14000, 15000, 14000};
int gCamSpeedHeights[7] = {0, 0, 5500, 5700, 5700, 5500, 6500};
int gCamFreeDist[7] = {0, 0, 8000, 11000, 14000, 16000, 14000};
int gCamFreeHeights[7] = {0, 0, 5500, 6000, 6500, 6500, 6500};
int gCamTrialDist[7] = {0, 0, 8000, 11000, 14000, 16000, 14000};
int gCamTrialHeights[7] = {0, 0, 5500, 6000, 6500, 6500, 6500};
int gCamCross2PDist[14] = {0, 0, 23000, 26000, 29000, 31000, 14000,
                           0, 0, 5500,  6000,  6500,  6500,  6500};
int gCamSpeed2PDist[14] = {0, 0, 23000, 26000, 29000, 30000, 14000,
                           0, 0, 5500,  5700,  5700,  5500,  6500};
int gCamFree2PDist[7] = {0, 0, 23000, 26000, 29000, 31000, 14000};
int gCamFree2PHeights[7] = {0, 0, 6500, 7500, 8500, 8500, 8500};
int gCamTrial2PDist[7] = {0, 0, 23000, 26000, 29000, 31000, 14000};
int gCamTrial2PHeights[7] = {0, 0, 6500, 7500, 8500, 8500, 8500};

char gNothingToTrackText[] = "NOTHING TO TRACK";

/* The file's uninitialized globals, its .sbss (0x800CB2F0-0x800CB368;
 * docs/data_map.md, ".bss"). The file is built with -fconserve-space (the
 * Makefile): each is a common symbol, in psylink's order of their names
 * (maspsx_plus.py, "Commons"). gCamCollider is the object the collision helpers
 * get as their self (unread). The 0x6C bytes after the view's tables nothing
 * reads (a word, then 0x68 bytes on 8). */
CamCollider gCamCollider;
int *gCamViewHeights;
int *gCameraViewDistances;
int gCameraViewUnusedInt;
int gCameraReserved[26];

/* chunk_31's head, to MatRotationSV (0x8004FE58), this file's deferred inline
 * (docs/source_files.md) */

/* A bike's state, the race's bikes (docs/matching/issue-32-langimg-chunk31.md)
 */

/* A matrix from p's rotation and position, passed to Frustum::Transform. */
void CModuleMr3::ViewFrustum(Camera *camera, Frustum *frustum) {
  Matrix view;

  camera->SetLook();
  camera->SetView();
  view = camera->m_inverse;
  view.SetTrans(camera->m_pos);
  frustum->Transform(&view);
}

void CModuleMr3::UpdateFrustums() {
  int i = 0;
  Frustum *frustum = m_frustums;
  int *screenId = m_viewScreen;
  Mr3Flags *flags = m_playerFlags;

  for (; i < PLAYER_COUNT; i++) {
    if (flags->b0) {
      Screen *screen = gDisplay->SelectScreen(*screenId);

      if (screen->m_camera) {
        ViewFrustum(screen->m_camera, frustum);
      }
    }
    frustum++;
    screenId++;
    flags++;
  }
}

void CModuleMr3::UseCamera(Camera *camera) { gViewMatrix = &camera->m_viewRot; }

/* pos moved by CamCollider::ProbeFloor; when it hit a wall, pushed back out
 * along the normal, flat. */
int CamCollider::Slide(Vector3 *pos, CollPos *walker) {
  Vector3 moved;
  Vector3 normal;
  Vector3 push;
  Vector3 alongNormal;
  Vector3 *normalOut = &normal;
  Vector3 *pushOut;
  Vector3 *alongNormalOut;
  int hits;

  moved = *pos;
  hits = ProbeFloor(&moved, walker, normalOut);
  if (hits & HIT_WALL) {
    moved -= *pos;
    pushOut = &push;
    alongNormalOut = &alongNormal;
    alongNormalOut->SetMul(moved.Dot(*normalOut), *normalOut);
    pushOut->SetDiv(*alongNormalOut, 0x1000);
    push.vy = 0;
    *pos += *pushOut;
  }
  return hits;
}

// A point, with an empty constructor
struct P31 {
  Vector3 v;

  P31() {}
};
// A probe's offset, in 256ths
struct ProbeOffset {
  signed char x, y, z;
};
/* The start of the file's .data (0x800C66EC): the probes' offsets, the race
 * kinds' flags by track and a level pointer chunk_27, 28, 36c, 69 and 71 read.
 * The two tables are const: their reads are unchanging, so sched2 may move
 * them over stores (CamCollider::ProbeFloor), and at the file's -G5956 they are
 * small data all the same, so they stay in this file's data */
extern const ProbeOffset gCamProbeOffsets[CamCollider::PROBE_COUNT] = {
    {0, -11, 0}, {8, 0, 8}, {-8, 0, 8}, {-8, 0, -8}, {8, 0, -8}};
extern const signed char gTrackWallProbes[20] = {0, 0, 0, 0, 1, 1, 0, 1, 1, 1,
                                                 1, 1, 1, 1, 1, 1, 1, 1, 0, 0};
TrackList *TrackList::s_instance = 0;
// collision.h's, on its face as the char * it's read through

/* pos kept on the floor: five probes around it walked to their cells; HIT_FLOOR
 * when the centre one is under the floor (pos raised to it), HIT_WALL when a
 * side one hit a wall (pos moved to the nearest, normal its plane). What makes
 * it match: the tables const (the race kind's flag and the second loop's
 * offsets are unchanging reads, which sched2 lifts over the spill stores and
 * over candidate's and found's), VecSubTo declared void (its v0 set no longer
 * blocks candidate.vz's register), the walkers' array a class with its
 * constructor and destructor (the loops are GCC's), the copies field by field
 * (a block move takes $t7-$t9 as spill registers, the original reloads
 * everything through $t6), the constant 1 tested (a pseudo that reload
 * rematerialises), separate counters for the loops, minDist and found declared
 * in the second's block. */
int CamCollider::ProbeFloor(Vector3 *pos, CollPos *walker, Vector3 *normal) {
  int hit[PROBE_COUNT];
  P31 probes[PROBE_COUNT];
  CollPos walkers[PROBE_COUNT];
  Vector3 best;
  Vector3 candidate;
  int hasWalls;
  int hits;
  int i;
  int centreY;
  int one;
  int j;

  hits = 0;
  one = 1;
  hasWalls = gTrackWallProbes[gGameState.m_track];
  for (i = 0; i < PROBE_COUNT; i++) {
    int edge;

    probes[i].v.Set(*pos);
    probes[i].v.vx += gCamProbeOffsets[i].x << 8;
    probes[i].v.vy += gCamProbeOffsets[i].y << 8;
    probes[i].v.vz += gCamProbeOffsets[i].z << 8;
    walkers[i].CopyFrom(walker);
    edge = walkers[i].Move(&probes[i].v);
    hit[i] = edge >= 0;
    if (edge >= 0) {
      walkers[i].m_face->m_edgeParts[edge].Direction(&walkers[i].m_sidePlane,
                                                     12);
    }
  }
  if (one) {
    int floorY;

    centreY = probes[0].v.vy;
    floorY = walkers[0].m_face->Height(&walkers[0].m_pos, 0);
    if (centreY < floorY) {
      hits = HIT_FLOOR;
      pos->vy += floorY - centreY;
    }
  }

  if (hasWalls) {
    u32 minDist;
    int found;
    minDist = (u32)-1;
    found = 0;
    for (j = 1; j < PROBE_COUNT; j++) {
      if (hit[j]) {
        u32 dist;
        signed char offsetX = gCamProbeOffsets[j].x;
        signed char offsetZ = gCamProbeOffsets[j].z;

        found = 1;
        candidate.vx = walkers[j].m_pos.vx - (offsetX << 8);
        candidate.vy = pos->vy;
        candidate.vz = walkers[j].m_pos.vz - (offsetZ << 8);
        Vector3 toWalker = candidate - walker->m_pos;
        dist = toWalker.ExactLength();
        if (dist < minDist) {
          minDist = dist;
          best.Set(candidate);
          if (normal) {
            normal->Set(walkers[j].m_sidePlane);
          }
        }
      }
    }
    if (found) {
      hits |= HIT_WALL;

      pos->vx = best.vx;
      pos->vz = best.vz;
    }
  }
  return hits;
}

int CamCollider::KeepClear(Camera *camera, CollPos *walker) {
  return Slide(&camera->m_pos, walker);
}

// The bodies of the inlines called above: their copies end the file
#include "langimg/race.h"
#include "langimg/vecmath_late.h"
