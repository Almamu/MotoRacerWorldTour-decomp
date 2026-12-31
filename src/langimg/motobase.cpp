#include "langimg/motobase.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include <libgte.h>

/* The game's code built with GCC 2.91.66: a bike's model object's base class,
 * the class CobjetMotoHumain derives from (docs/source_files.md). One original
 * file: the old chunk_38's tail and chunk_41's head, from the constructor
 * (0x80062E40) to this file's copy of Matrix::Rotation (an inline, written at
 * the end of the file). Its data is the three tables of speeds and the class's
 * vtable (0x800C7644-0x800C7684). */

extern short gRevsSpeedTables[6]; // three tables of speeds, by kind
extern short gRevsSpeedTable1[6];
extern short gRevsSpeedTable2[8];

/* The constructor: Cobjet's, the vtable, its fields. */
MotoBase::MotoBase() {
  m_unused5A = 1;
  m_topSpeed = KMH(108);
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
  m_flags |= FLAG_BIKE; // racecamera.cpp reads it so
  m_pos.SetAll(0);
  m_angles.SetAll(0);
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
  m_sinceCrash = SECONDS(10);
  m_stepped = 0;
  m_sinceHit = SECONDS(10);
  m_spinTime = 0;
  m_lastPos.SetAll(0);
  m_rearPos.SetAll(0);
  m_frontPos.SetAll(0);
  m_floorNormal.Set(0, ONE, 0);
  m_forwardAxis.Set(0, ONE, 0);
  m_onGround = GROUND_BOTH;
  m_groundHistory = 0;
  m_groundCount = 0;
  m_groundPitch = 0;
  m_offRoad = 0;
  m_unused144 = 0;
  m_far = 0;
  m_keepNear = 0;
  m_avoidEased.SetAll(0);
  m_avoidPush.SetAll(0);
  m_sidePushOther.SetAll(0);
  m_sidePush.SetAll(0);
  m_avoidVel.SetAll(0);
  m_avoidVelDecay.SetAll(0);
  m_avoidSpeed = 0;
  m_sideOffset = 0;
  m_justPlaced = 0;
  ResetDrive(this);
  m_racePos.Unset();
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
  o->m_baseVelocity.SetAll(0);
  // A workaround (the permuter's): with o stepped and back, the vector's
  // address takes $v0 and the first REVS(0.1) is loaded after its stores, as in
  // the original; without it GCC loads the constant first and the address goes
  // to $v1 (13 off).
  o++;
  o--;
  o->m_idleRevs = REVS(0.1);
  o->m_revsShown = o->m_hudSpeed = REVS(0.1);
  o->m_onGround = GROUND_BOTH;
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
  o->m_moveVel.SetAll(0);
  o->KeepLast();
  o->m_lastUnusedFlag = o->m_unusedFlag;
  o->m_wallHitVolume = 0;
  o->m_bumpVolume = 0;
  o->m_landVolume = 0;
  o->m_unusedFlag = 0;
}

/* The current values kept as the last ones. */
void MotoBase::KeepLast() {
  m_lastRearPos.Set(m_rearPos);
  m_lastFrontPos.Set(m_frontPos);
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

/* Its gear and revs from its speed: the speed's fraction of the top speed
 * looked up in its motor kind's table of the gears' top fractions. */
void MotoBase::RevsFromSpeed() {
  int speedFraction;
  int gear;
  short *gearTop;
  int gearRevs;

  m_accel = (m_forwardSpeed - m_lastForwardSpeed) / gTimer.m_frameMs;
  if (m_forwardSpeed <= m_lastForwardSpeed) {
    m_braking = 1;
    m_throttleHeld = 0;
    m_throttleOn = 0;
  } else {
    m_braking = 0;
    m_throttleHeld = 1;
    m_throttleOn = 1;
  }
  speedFraction = m_forwardSpeed / (m_topSpeed / ONE);
  if (speedFraction >= ONE) {
    speedFraction = ONE - 1;
  }
  gear = 1;
  if (m_motorKind == MOTOR_ROAD) {
    gearTop = gRevsSpeedTables;
  } else if (m_motorKind == MOTOR_DIRT) {
    gearTop = gRevsSpeedTable1;
  } else {
    gearTop = gRevsSpeedTable2;
  }
  while (*gearTop < speedFraction) {
    gearTop++;
    gear++;
  }
  m_gearShown = gear;
  gearRevs = speedFraction * *gearTop / ONE;
  m_revsShown = gearRevs;
  m_revs = m_revsShown =
      m_idleRevs + (REVS(1.0) - m_idleRevs) * m_revsShown / ONE;
}

/* 0x84 = ((0x64 - 0x78) * (gTimer.m_frameRate >> 6)) >> 6, per component. */
void MotoBase::UpdateVelocity() {
  m_moveVel.Set((m_pos - m_lastPos) * (gTimer.m_frameRate >> 6) >> 6);
}

int MotoBase::GetSteerAngle() { return m_steerAngle; }

void MotoBase::SetSteerAngle(int angle) { m_steerAngle = angle; }

int MotoBase::GetBarAngle() { return m_barAngle; }

void MotoBase::SetBarAngle(int angle) { m_barAngle = angle; }

/* The angle in 4096ths of a turn: radians (4.12) over 2 pi. */
int MotoBase::BarTurn() { return (m_barAngle << 12) / FIXED_TWO_PI; }

// An empty method in two vtables: its vector, passed by value in $a1-$a3,
// goes to its stack home (the stores are ordinary insns, so one fills the
// jr delay slot). A varargs function saves $a0 too.
void MotoBase::Bounce(Vector3 normal, int k) {}

void MotoBase::GetPlace(int *sec, int *pt) {
  if (sec) {
    *sec = m_racePos.m_sec1;
  }
  if (pt) {
    *pt = m_racePos.m_pt1;
  }
}

// A vector turned by m, and moved: one call each, so their address arguments
// are rebuilt at each call (MotoBase::PlaceColl)
inline void Matrix::RotateInto(Vector3 *v, Vector3 *out) { Rotate(v, out); }
inline void Vector3::Add(const Vector3 *t) { *this += *t; }
/* The cells under the object and at MOTO_BASE_COLL_REACH to either side, pushed
 * into its states. The two turns' calls are one-call inlines, so &reach is
 * built for each (its register born only at the sum, through pReach), with
 * &yaw.t taken between the first two calls and &out before the turn. */
void MotoBase::PlaceColl(CollSurface *surface) {
  Vector3 at;
  Matrix yaw;
  Matrix rot;
  Vector3 out;
  Vector3 reach;
  Vector3 ahead;
  Vector3 behind;
  CollFace *face;
  Vector3 *pos;
  Vector3 *yawMove;
  Vector3 *pOut;
  Vector3 *pReach;

  m_justPlaced = 0;
  at = m_pos;
  pos = &m_pos;
  face = surface->FaceAt(&at);
  m_bodyColl->Place(face, &at);
  rot.Rotation(&m_angles);
  rot.t[2] = 0;
  rot.t[1] = 0;
  rot.t[0] = 0;
  yaw.YawFrom(rot);
  pOut = &out;
  ahead.Set(0, 0, MOTO_BASE_COLL_REACH);
  yaw.RotateInto(&ahead, &reach);
  yawMove = yaw.Trans();
  reach.Add(yawMove);
  pReach = &reach;
  pOut->SetSum(*pos, *pReach);
  at.Set(out);
  face = surface->FaceAt(&at);
  m_aheadColl->Place(face, &at);
  m_frontColl->Place(face, &at);
  behind.Set(0, 0, MOTO_BASE_COLL_REACH);
  yaw.RotateInto(&behind, &reach);
  reach.Add(yawMove);
  out.SetDiff(*pos, reach);
  at.Set(out);
  face = surface->FaceAt(&at);
  m_behindColl->Place(face, &at);
  m_rearColl->Place(face, &at);
}

/* The states copied from source. */
void MotoBase::CopyColl(MotoBase *source) {
  m_bodyColl->CopyFrom(source->m_bodyColl);
  m_aheadColl->CopyFrom(source->m_aheadColl);
  m_behindColl->CopyFrom(source->m_behindColl);
  m_rearColl->CopyFrom(source->m_rearColl);
  m_frontColl->CopyFrom(source->m_frontColl);
}

int MotoBase::FrontSurface() {
  int surface = 0;

  if (m_frontColl && m_frontColl->m_face) {
    surface = m_frontColl->m_face->m_surface;
  }
  return surface;
}

int MotoBase::RearSurface() {
  int surface = 0;

  if (m_rearColl && m_rearColl->m_face) {
    surface = m_rearColl->m_face->m_surface;
  }
  return surface;
}

int MotoBase::Speed() { return m_hudSpeed; }

/* Each AI bike in turn: the others within range ahead and behind passed to
 * MotoBase::Avoid. */
void MotoBase::AvoidBikes(MotoBase *bike, CModuleMr3 *module) {
  RaceEntry *self = bike->m_entry;
  int pushMax; // the push's limit, by the discipline (tuning)

  switch (module->m_race->m_settings->m_discipline) {
  case RaceSettings::DISCIPLINE_MOTOCROSS:
  case 4: // the unnamed off-road discipline (RaceSettings)
    pushMax = METRES(3);
    break;
  case RaceSettings::DISCIPLINE_SUPERCROSS:
  case RaceSettings::DISCIPLINE_TRIAL:
  case RaceSettings::DISCIPLINE_FREESTYLE:
    pushMax = METRES(4);
    break;
  case RaceSettings::DISCIPLINE_SPEED:
  case RaceSettings::DISCIPLINE_DRAGSTER:
  case RaceSettings::DISCIPLINE_TRAFFIC:
    pushMax = METRES(2);
    break;
  }
  do {
    if (!bike->m_far) {
      Track *moduleTrack;
      RacePos *racePos;

      // A workaround: four do { } while (0) levels weigh moduleTrack's set
      // (refs 16 -> 20 over its life), so it outranks bike for the saved
      // registers as in the original ($s1 for moduleTrack, $s2 for bike;
      // docs/decomp.md, "Steering that stays").
      do {
        do {
          do {
            do {
              moduleTrack = module->m_track;
            } while (0);
          } while (0);
        } while (0);
      } while (0);
      // The track three ways, as the original's registers have it:
      // moduleTrack, from the module; gapTrack, the first loop's Gap argument,
      // set before the test and again at the end of the body (reorg then fills
      // the second test's delay slot with the first copy and the body's last
      // branch with the second); and track, the copy both loops read the
      // look-ahead from and the second calls Gap on.
      Track *gapTrack;

      if (moduleTrack->m_enabled &&
          (gapTrack = moduleTrack, bike->m_racePos.m_next)) {
        RaceEntry *entry = bike->m_racePos.m_prev;
        MotoBase *other;
        int gap;
        Track *track;

        track = moduleTrack;
        racePos = &bike->m_racePos;
        while (other = entry->m_bike,
               gap = gapTrack->Gap(racePos, &other->m_racePos),
               gap <= track->m_aiLookAhead) {
          if (gap < -0x1FFF) { // too far behind (tuning)
            break;
          }
          {
            Vector3 *pos = &other->m_pos;
            Vector3 *vel = &other->m_baseVelocity;
            int speed = other->m_moveSpeed;

            bike->Avoid(pos, vel, speed, pushMax, other, gap);
          }
          entry = other->m_racePos.m_prev;
          if (entry == bike->m_entry) {
            break;
          }
          gapTrack = track;
        }
        entry = bike->m_racePos.m_next;
        while (other = entry->m_bike,
               gap = track->Gap(racePos, &other->m_racePos),
               gap <= track->m_aiLookAhead) {
          if (gap <= 0) {
            break;
          }
          {
            Vector3 *pos = &other->m_pos;
            Vector3 *vel = &other->m_baseVelocity;
            int speed = other->m_moveSpeed;

            bike->Avoid(pos, vel, speed, pushMax, other, gap);
          }
          entry = other->m_racePos.m_next;
          if (entry == bike->m_entry) {
            break;
          }
        }
      }
    }
    bike = bike->m_racePos.m_next->m_bike;
  } while (bike->m_entry->Kind() == RaceEntry::KIND_AI &&
           self != bike->m_entry);
}

/* Another bike close by (at pos, its velocity vel, at otherSpeed, gap along
 * the track): this one's push away from it (up to pushMax) and its speed
 * limit behind it. The distances and speeds' limits are tuning. */
void MotoBase::Avoid(Vector3 *pos, Vector3 *vel, int otherSpeed, int pushMax,
                     MotoBase *other, int gap) {
  // part: the vector worked on (the own velocity's perpendicular, a quarter of
  // the push, the other's heading)
  Vector3 otherDir, push, ownVel, aheadStep, otherVel, offset, relVel,
      approachVel, backDir, sideDir, alongPush, part, newVel;
  int closing, speedKept, speed, dist, strength, close, reach, farDist,
      nearDist;
  Vector3 *sidePush;
  Vector3 *pPush;
  Vector3 *pOwnVel;

  if (m_entry->m_bike->m_human) {
    return;
  }
  otherDir = *vel;
  speedKept = otherSpeed;
  speed = m_moveSpeed;
  otherDir.Normalize();
  // the offset from a point just ahead of the other, flat and turned to the
  // side it's on (its dot product unused: push is set again below)
  push = m_pos;
  pOwnVel = &ownVel;
  aheadStep.SetMul(otherDir, 2);
  ownVel.SetSum(*pos, aheadStep);
  push -= ownVel;
  push.vy = 0;
  if (gap < 0) {
    push.vx = -push.vx;
    push.vz = -push.vz;
  }
  ownVel = m_baseVelocity;
  ownVel.vy = 0;
  otherVel = *vel;
  otherVel.vy = 0;
  offset.SetDiff(m_pos, *pos);
  relVel.SetDiff(otherVel, ownVel);
  closing = offset.Dot(relVel);
  pOwnVel->Dot(push);
  dist = offset.Length();
  close = 0;
  if (closing > 0x400) {
    close = 1;
  } else if (closing > 0 && dist < METRES(5)) {
    close = 1;
  } else if (offset.Dot(ownVel) < 0 && dist < METRES(3)) {
    close = 1;
  }
  push.Set(offset);
  if (!close) {
    return;
  }
  approachVel = ownVel;
  approachVel -= otherVel;
  if (approachVel.Dot(push) < 0) {
    int approachSpeed = approachVel.Length();

    if (gRace->m_race->m_settings->m_discipline ==
        RaceSettings::DISCIPLINE_DRAGSTER) {
      reach = approachSpeed;
      reach <<= 3;
    } else {
      reach = approachSpeed;
      reach <<= 1;
    }
    if (reach > METRES(64)) {
      reach = METRES(64);
    }
  } else {
    reach = 0;
  }
  if (reach < METRES(4)) {
    reach = METRES(4);
  }
  backDir.SetNeg(ownVel);
  backDir.Normalize();
  sideDir.SetPerpY(backDir);
  {
    // the offset's parts, along and across, over the reach each way (4.12)
    int along = (backDir.Dot(push) << 12) / reach;
    int across = (sideDir.Dot(push) << 12) / METRES(3);

    strength = MathSqrt(across * across + along * along);
  }
  if (strength < FIXED(5.0 / 6)) {
    strength = FIXED(5.0 / 6);
  }
  {
    int scale = strength > ONE ? ONE : strength;

    if (scale < m_avoidSpeed) {
      m_avoidSpeed = scale;
    }
  }
  if (!strength) {
    strength = 1;
  }
  strength = ONE * ONE / strength;
  alongPush = ownVel;
  strength *= 10000;
  strength >>= 12;
  alongPush.Normalize();
  alongPush *= alongPush.Dot(push);
  alongPush >>= 12;
  push -= alongPush;
  if (pushMax < strength) {
    strength = pushMax;
  } else if (strength < -pushMax) {
    strength = -pushMax;
  }
  pPush = &push;
  pPush->Normalize();
  *pPush *= strength;
  *pPush >>= 12;
  push.vy = 0;
  part.vx = ownVel.vz;
  part.vy = 0;
  part.vz = -ownVel.vx;
  if (part.Dot(*pPush) > 0) {
    sidePush = &m_sidePushOther;
  } else {
    sidePush = &m_sidePush;
  }
  if (other && otherSpeed >= speed + METRES_PER_SECOND(0.5)) {
    part.SetShr(*pPush, 2);
    m_avoidPush += part;
    part.SetShr(*pPush, 2);
    *sidePush += part;
  } else {
    m_avoidPush += *pPush;
    *sidePush += *pPush;
  }
  farDist = METRES(2);
  nearDist = METRES(1);
  if (other && other->m_human) {
    if (gRace->m_race->m_settings->m_discipline ==
        RaceSettings::DISCIPLINE_SUPERCROSS) {
      farDist = METRES(2.5);
    } else {
      farDist = METRES(4);
    }
    nearDist = METRES(1.5);
  }
  if (speed > METRES_PER_SECOND(1) && dist < farDist) {
    int approach = approachVel.Dot(push);

    if (speedKept && approach < 0) {
      Vector3 *avoidVel;
      int ownSpeed;
      Vector3 *pNewVel;

      part = otherVel;
      part.Normalize();
      ownSpeed = ownVel.Length();
      avoidVel = &m_avoidVel;
      avoidVel->Set(part);
      *avoidVel *= ownSpeed >> 4;
      *avoidVel >>= 8;
      pNewVel = &newVel;
      Vector3 backVel = -ownVel;
      pNewVel->SetSum(backVel, *avoidVel);
      avoidVel->Set(newVel);
      if (nearDist < dist) {
        avoidVel->MulFix(((farDist - dist) << 12) / (farDist - nearDist));
      }
      pNewVel->SetShr(*avoidVel, 4);
      m_avoidVelDecay.Copy(newVel);
    }
  }
}

void MotoBase::KeepGround() {
  if (++m_groundCount > MOTO_BASE_GROUND_HISTORY_MAX) {
    m_groundCount = MOTO_BASE_GROUND_HISTORY_MAX;
  }
  m_groundHistory <<= 2;
  m_groundHistory |= m_onGround & GROUND_BOTH;
}

/* The file's data (0x800C7644): the three tables of speeds (each gear's top,
 * a fraction of the top speed in 4.12; tuning), then the vtable. */
short gRevsSpeedTables[6] = {FIXED(0.49), FIXED(0.6),  FIXED(0.72),
                             FIXED(0.83), FIXED(0.95), FIXED(1)};
short gRevsSpeedTable1[6] = {FIXED(0.4),  FIXED(0.6), FIXED(0.72),
                             FIXED(0.87), FIXED(1),   0};
short gRevsSpeedTable2[8] = {FIXED(0.4), FIXED(0.55), FIXED(0.75), FIXED(0.92),
                             FIXED(1),   0,           0,           0};

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
