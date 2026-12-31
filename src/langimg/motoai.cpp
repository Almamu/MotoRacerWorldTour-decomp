#include "common.h"
#include "langimg/bike.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/hud.h"
#include "langimg/motobase.h"
#include "langimg/motor.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/rumble.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <libgte.h>
#include <stdlib.h>

/* The game's code built with GCC 2.91.66: the AI's bike, motobase.h's MotoAi,
 * on chunk_41's MotoBase (docs/source_files.md). One original file: chunk_41's
 * tail (from the constructor, 0x80064340), the old chunk_42 and chunk_43 and
 * chunk_44's head, to this file's copy of Matrix::Rotation (an inline, written
 * at the end of the file; chunk_41 ends with its own). Its data is the class's
 * vtable (0x800C7684), its .sbss the class's static members
 * (0x800CB428-0x800CB478). */

// The class's static members (motobase.h)
int MotoAi::s_track15C;
int MotoAi::s_pressureMax;
int MotoAi::s_followCapGap;
int MotoAi::s_nearMin;
int MotoAi::s_followSlowGap;
int MotoAi::s_nearMax;
int MotoAi::s_pressMin;
int MotoAi::s_pressMax;
int MotoAi::s_slowAccel;
int MotoAi::s_drifts;
int MotoAi::s_slowMaxSpeed;
int MotoAi::s_followMargin;
int MotoAi::s_breakGap;
int MotoAi::s_closeStopGap;
int MotoAi::s_closeFollowGap;
int MotoAi::s_track170;
int MotoAi::s_groupCount;
int MotoAi::s_800CB46C;
int MotoAi::s_800CB470;
int MotoAi::s_slowLineScale;

/* Was chunk_41's tail (docs/matching/issue-42-langimg-chunk41.md) */

/* The constructor: the base's, the vtable, eight elements with empty
 * constructors, its fields. */
MotoAi::MotoAi() {
  Vector3 *pos;
  SVector *angles;
  u8 *element;
  int count;

  element = (u8 *)this;
  count = 7;
  do {
    element += 4;
  } while (--count != -1);
  pos = &m_pos;
  angles = &m_angles;
  m_human = 0;
  m_unused5A = 0;
  pos->vx = 0;
  pos->vy = 0;
  pos->vz = 0;
  angles->vx = 0;
  angles->vy = 0;
  angles->vz = 0;
  UpdateMatrix();
  s_drifts = 0;
}

MotoAi::~MotoAi() {}

// File-static, as SlopeAngle and WithBarAngle: MotoAi's vtable is this file's,
// and GCC 2.91 writes an inline method of it out of line here (a copy the
// original doesn't have)
static inline void RotFromAngles(MotoAi *bike) {
  Matrix rot;
  Matrix yawPitch;
  Matrix yawRot;
  SVector yawAngles;
  Matrix pitchRot;
  SVector pitchAngles;
  Matrix leanRot;
  SVector leanAngles;
  SVector *angles = &bike->m_angles;

  bike->m_pitch = angles->vx;
  bike->m_yaw = angles->vy;
  bike->m_lean = angles->vz;
  yawAngles.Set(0, bike->m_yaw, 0);
  yawRot.RotationNoTrans(&yawAngles);
  pitchAngles.Set(-bike->m_pitch, 0, 0);
  pitchRot.RotationNoTrans(&pitchAngles);
  yawRot.Mul(&pitchRot, &yawPitch);
  pitchRot.Trans()->RotateGte((Vector3 *)yawPitch.t);
  *(yawPitch.Trans()) += *yawRot.Trans();
  leanAngles.Set(0, 0, -bike->m_lean);
  leanRot.RotationNoTrans(&leanAngles);
  yawPitch.Mul(&leanRot, &rot);
  leanRot.Trans()->RotateGte((Vector3 *)rot.t);
  *rot.Trans() += *(yawPitch.Trans());
  bike->m_rot = rot;
}

/* The matrix from the angles (y, then x, then z), the forward vector through
 * it, the positions kept. */
void MotoAi::UpdateMatrix() {
  RotFromAngles(this);
  {
    Vector3 out;
    Vector3 forward;
    Matrix *rot = &m_rot;
    Vector3 *pOut = &out;

    forward.Set(0, 0, ONE);
    rot->Rotate(&forward, pOut);
    *pOut += *(m_rot.Trans());
    m_lastTurnDir.Set(*pOut);
    m_dir.Set(m_lastTurnDir);
    rot->t[2] = 0;
    rot->t[1] = 0;
    rot->t[0] = 0;
    rot->SetTrans(m_pos);
    m_prevLastPos.Set(m_lastPos);
    m_lastPos.Set(m_pos);
  }
}

/* The model's reset: its motion state (chunk_42's MotoAi::ResetMotion's stores
 * and more), its state on the floor, its lane from the race's kind and its
 * index. The -1 for 0x400 is stored last before the matrices (the original sets
 * it in $v1 above the stores through 0x318's address), and CollPos::Move
 * returns an int (0x220's reload after it in $v1). */
void MotoAi::Reset(CModuleMr3 *module) {
  Matrix *rot;

  MotoBase::Reset();
  ClearPoints();
  m_groundEvent = GROUND_NONE;
  m_groundRate = 0;
  m_lastGroundRate = 0;
  m_groundLevel = ONE;
  m_dt = 0;
  m_frameMs = 0;
  m_speed = 0;
  m_lastPos.Set(m_pos);
  m_prevLastPos.Set(m_lastPos);
  m_lean = 0;
  m_yaw = 0;
  m_pitch = 0;
  m_velocity.Zero();
  m_unused30C.Zero();
  m_unused318.Zero();
  rot = &m_rot;
  m_unused338 = 0;
  m_unused344 = 0;
  m_laneOffset = 0;
  m_unused354 = 0;
  m_unused350 = 0;
  m_takeoff = 0;
  m_justLanded = 0;
  m_landFrames = 0;
  m_hitFrames = 0;
  m_touchedFloor = 0;
  m_takeoffVel.vy = 0;
  m_launchVy = 0;
  m_pitchMove = 0;
  m_pitchTurn = 0;
  m_jump = JUMP_NONE;
  m_jumpGate = -1;
  rot->Identity();
  rot->t[0] = rot->t[1] = rot->t[2] = 0;
  m_dir.SetAll(0);
  m_lastDir.SetAll(0);
  m_lastTurnDir.SetAll(0);
  m_floorY = 0;
  m_floorUp.SetAll(0);
  m_slopeAccel = 0;
  m_accelNow = 0;
  m_airPitch = 0;
  m_playerGap = 0;
  m_aim.Set(RACE_POS_UNSET, RACE_POS_UNSET, RACE_POS_UNSET);
  m_pitchDrop = 0;
  m_driftYaw = 0;
  m_driftRot.Identity();
  s_pressureMax = 0;
  m_unused428 = 0;
  m_unused36C = 0;
  m_easeAirPitch = 0;
  m_easeAirYaw = 0;
  m_surface = 0;
  m_targetSpeed = 0;
  m_breakTime = SECONDS(m_breakSecs);
  m_pressTime = SECONDS(m_pressSecs);
  m_hit = 0;
  if (m_bodyColl) {
    Vector3 at;

    m_bodyColl->m_face = 0;
    m_bodyColl->m_lastFace = 0;
    m_bodyColl->m_pos.Set(m_pos);
    at = m_pos;
    m_bodyColl->Move(&at);
    if (m_bodyColl->m_face) {
      m_pos.vy = m_bodyColl->m_face->Height(&at, 0);
    }
  }
  m_behaviour = BEHAVIOUR_START;
  m_starting = 1;
  if (module->m_track->m_startLines && m_entry) {
    if (m_discipline == RaceSettings::DISCIPLINE_SPEED ||
        m_discipline == RaceSettings::DISCIPLINE_DRAGSTER ||
        m_discipline == RaceSettings::DISCIPLINE_TRAFFIC) {
      switch (module->m_track->m_startLines) {
      case 1:
        m_racePos.m_lane = 0;
        break;
      case 2:
        if (m_settings == 0 || m_settings == 2) {
          m_racePos.m_lane = 1;
        } else {
          m_racePos.m_lane = 0;
        }
        break;
      default:
        m_racePos.m_lane =
            (m_entry->m_grid + 1) % module->m_track->m_startLines;
        break;
      }
    } else {
      switch (module->m_track->m_startLines) {
      case 1:
        m_racePos.m_lane = 0;
        break;
      case 2:
        if (m_settings == 1 || m_settings == 2) {
          m_racePos.m_lane = 0;
        } else {
          m_racePos.m_lane = 1;
        }
        break;
      case 4:
        switch (m_settings) {
        case 0:
          m_racePos.m_lane = 2;
          break;
        case 1:
          m_racePos.m_lane = 0;
          break;
        case 2:
          m_racePos.m_lane = 1;
          break;
        case 3:
          m_racePos.m_lane = 3;
          break;
        }
        break;
      default:
        m_racePos.m_lane = m_entry->m_grid % module->m_track->m_startLines;
        break;
      }
    }
  }
  m_avoidEased.Zero();
  m_sideOffset = 0;
  m_target = 0;
  m_driveFlags = 0;
  {
    int category = m_entry->m_info->m_category;

    // the race's category: 1 to 4 the dirt bikes', 5 and 6 the road bikes'
    if (category > 0) {
      if (category < 5) {
        m_motorKind = MOTOR_DIRT;
      } else if (category < 7) {
        m_motorKind = MOTOR_ROAD;
      }
    }
  }
}

void MotoAi::Setup(CModuleMr3 *module, RaceEntry *entry, int tuning) {
  int skill, invSkill, top;

  if (entry->m_info->m_category == 5) { // a road category (5 and 6)
    m_unused334 = 700;
  } else {
    m_unused334 = 350;
  }
  switch (gGameState.m_difficulty) {
  case 0:
    skill = module->m_track->m_aiSkill[0] + gGameState.m_aiSkill;
    break;
  case 1:
    skill = module->m_track->m_aiSkill[1] + gGameState.m_aiSkill;
    break;
  default:
    skill = module->m_track->m_aiSkill[2] + gGameState.m_aiSkill;
    break;
  }
  if (skill < FIXED(0.1)) {
    skill = FIXED(0.1);
  }
  invSkill = 2 * ONE - skill;
  m_accel0 = MULSHIFT(module->m_aiTunings[tuning].m_accel0, skill, 12);
  m_decel = module->m_aiTunings[tuning].m_decel;
  m_launchScale =
      MULSHIFT(module->m_aiTunings[tuning].m_launchScale, skill, 12);
  m_lineScale = MULSHIFT(module->m_aiTunings[tuning].m_lineScale, skill, 12);
  top = MULSHIFT(module->m_aiTunings[tuning].m_maxSpeed, skill, 12);
  m_maxSpeed = top;
  m_lineBase = module->m_aiTunings[tuning].m_lineBase;
  m_group = module->m_aiTunings[tuning].m_group;
  m_breakSecs = MULSHIFT(module->m_aiTunings[tuning].m_breakSecs, invSkill, 12);
  m_pressSecs = MULSHIFT(module->m_aiTunings[tuning].m_pressSecs, invSkill, 12);
  m_behindBoost =
      MULSHIFT(module->m_aiTunings[tuning].m_behindBoost, skill, 12);
  m_aheadBoost = MULSHIFT(module->m_aiTunings[tuning].m_aheadBoost, skill, 12);
  m_startAccel = MULSHIFT(module->m_aiTunings[tuning].m_startAccel, skill, 12);
  m_startDist = module->m_aiTunings[tuning].m_startDist;
  m_topSpeed = top;
  s_slowMaxSpeed = MULSHIFT(module->m_track->m_aiSlowMaxSpeed, skill, 12);
  s_slowLineScale = MULSHIFT(module->m_track->m_aiSlowLineScale, skill, 12);
  s_groupCount = module->m_track->m_groupCount;
  s_followCapGap = module->m_track->m_aiFollowCapGap;
  s_followSlowGap = module->m_track->m_aiFollowSlowGap;
  s_closeStopGap = module->m_track->m_aiCloseStopGap;
  s_closeFollowGap = module->m_track->m_aiCloseFollowGap;
  s_breakGap = MULSHIFT(module->m_track->m_aiBreakGap, invSkill, 12);
  s_slowAccel = MULSHIFT(module->m_track->m_aiSlowAccel, skill, 12);
  s_followMargin = module->m_track->m_aiFollowMargin;
  s_track15C = module->m_track->m_aiUnused15C;
  s_nearMax = module->m_track->m_aiNearMax;
  s_nearMin = module->m_track->m_aiNearMin;
  s_pressMax = MULSHIFT(module->m_track->m_aiPressMax, skill, 12);
  s_pressMin = MULSHIFT(module->m_track->m_aiPressMin, skill, 12);
  s_track170 = MULSHIFT(module->m_track->m_aiUnused170, skill, 12);
  switch (m_entry->m_info->m_category) {
  case 1:
    s_800CB46C = 1500;
    s_800CB470 = 800;
    s_drifts = 1;
    break;
  case 2:
    s_800CB46C = 1500;
    s_800CB470 = 800;
    s_drifts = 1;
    break;
  case 3:
    s_800CB46C = 1500;
    s_800CB470 = 800;
    s_drifts = 1;
    break;
  case 4:
    s_800CB46C = 1500;
    s_800CB470 = 800;
    s_drifts = 1;
    break;
  case 5:
    s_800CB46C = 1500;
    s_800CB470 = 800;
    s_drifts = 0;
    break;
  case 6:
    s_800CB46C = 1500;
    s_800CB470 = 800;
    s_drifts = 0;
    break;
  }
  {
    int discipline = module->m_race->m_settings->m_discipline;

    m_settings = tuning;
    m_discipline = discipline;
  }
}

int MotoAi::LineSpeed(int sec, int gate, int lane, int scale, int max,
                      Track *track) {
  TrackLine *line = &track->m_lists[sec].m_lines[lane][gate];
  int speed = line->m_height << 11;
  int base = m_lineBase;
  int result;

  if (base < speed) {
    speed = (scale * ((speed - base) >> 2) >> 10) + base;
  }
  result = speed;
  if (m_discipline == RaceSettings::DISCIPLINE_DRAGSTER) {
    result <<= 1;
  }
  if (m_driveFlags & DRIVE_HALF_LINE) {
    result >>= 1;
  }
  if (max < result) {
    result = max;
  }
  return result;
}

// A point of a section moved sideways to its lane
inline void TrackGateList::LanePoint(int gate, int lane, Vector3 *out,
                                     Vector3 *dir) {
  out->Set(m_gates[gate].m_pos);
  dir->vx = rcossin_tbl[(m_gates[gate].m_heading - DEGREES(90)) & 0xFFF][1];
  dir->vy = 0;
  dir->vz = rcossin_tbl[(m_gates[gate].m_heading - DEGREES(90)) & 0xFFF][0];
  *dir *= m_lines[lane][gate].m_offset << 9;
  *dir >>= 12;
  *out += *dir;
}

/* Two sections' lane points and their height difference over the distance. */
void MotoAi::Slope(int *out, Track *track) {
  if (out) {
    int gate = m_racePos.m_pt1;
    int fromHeight = track->m_lists[m_racePos.m_sec1]
                         .m_lines[m_racePos.m_lane][gate]
                         .m_height
                     << 11;
    int toHeight = track->m_lists[m_racePos.m_sec2]
                       .m_lines[m_racePos.m_lane][m_racePos.m_pt2]
                       .m_height
                   << 11;
    Vector3 fromPos, toPos, dir;
    int slope;

    if (fromHeight == toHeight) {
      *out = 0;
      return;
    }
    track->m_lists[m_racePos.m_sec1].LanePoint(gate, m_racePos.m_lane, &fromPos,
                                               &dir);
    track->m_lists[m_racePos.m_sec2].LanePoint(m_racePos.m_pt2,
                                               m_racePos.m_lane, &toPos, &dir);
    slope = (toHeight - fromHeight) * ((fromHeight + toHeight) >> 1);
    dir.SetDiff(toPos, fromPos);
    slope /= dir.Length();
    *out = slope;
    if (s_slowAccel < slope) {
      *out = s_slowAccel;
    }
  }
}

/* Was chunk_42: more of a bike's model
 * (docs/matching/issue-43-langimg-chunk42.md). */

/* Each bike of the run from this one: its target speed from the track's
 * sections (or the leader's), then its speed towards it. */
void MotoAi::Speeds(MotoAi *bike, int mask, Track *track) {
  Vector3 a, c, b;
  int two = 2;
  RaceEntry *own = bike->m_entry;
  Vector3 *pa = &a, *pc = &c, *pb = &b;

  do {
    if (track->m_enabled) {
      int target;
      int playerBit;

      if (bike->m_driveFlags & DRIVE_STOP) {
        target = 0;
      } else {
        int lineSpeed, slowSpeed;

        lineSpeed = 0;
        slowSpeed = 0;
        if ((bike->m_driveFlags & (DRIVE_SLOW | DRIVE_PLAYER_PACE)) != two) {
          int v;

          lineSpeed =
              bike->LineSpeed(bike->m_racePos.m_sec1, bike->m_racePos.m_pt1,
                              bike->m_racePos.m_lane, bike->m_lineScale,
                              bike->m_maxSpeed, track);
          v = bike->LineSpeed(bike->m_racePos.m_sec2, bike->m_racePos.m_pt2,
                              bike->m_racePos.m_lane, bike->m_lineScale,
                              bike->m_maxSpeed, track);
          lineSpeed += (v - lineSpeed) * bike->m_racePos.m_frac >> 12;
        }
        if (bike->m_driveFlags & (DRIVE_SLOW | DRIVE_PLAYER_PACE)) {
          int v;

          slowSpeed = bike->LineSpeed(
              bike->m_racePos.m_sec1, bike->m_racePos.m_pt1,
              bike->m_racePos.m_lane, s_slowLineScale, s_slowMaxSpeed, track);
          v = bike->LineSpeed(bike->m_racePos.m_sec2, bike->m_racePos.m_pt2,
                              bike->m_racePos.m_lane, s_slowLineScale,
                              s_slowMaxSpeed, track);
          slowSpeed += (v - slowSpeed) * bike->m_racePos.m_frac >> 12;
        }
        if (bike->m_driveFlags & DRIVE_PLAYER_PACE) {
          int otherSpeed = track->m_ringFirst->AiBike()->m_moveSpeed;
          int k = s_pressureMax >> 2;

          if (lineSpeed < otherSpeed) {
            if (bike->m_racePos.m_place < track->m_playerPlace ||
                track->m_playerPlace == -1) {
              otherSpeed += bike->m_aheadBoost;
            } else {
              otherSpeed += bike->m_behindBoost;
            }
            lineSpeed = (otherSpeed * k + lineSpeed * (0x400 - k)) >> 10;
          }
        } else if (lineSpeed < slowSpeed) {
          lineSpeed = slowSpeed;
        }
        if (bike->m_driveFlags & DRIVE_CAP_TARGET) {
          int otherSpeed = bike->m_target->m_moveSpeed;

          if (otherSpeed < lineSpeed) {
            lineSpeed = otherSpeed;
          }
        }
        if (bike->m_driveFlags & DRIVE_TARGET_MARGIN) {
          int otherSpeed = bike->m_target->m_moveSpeed + s_followMargin;

          if (otherSpeed < lineSpeed) {
            lineSpeed = otherSpeed;
          }
        }
        target = lineSpeed;
      }
      bike->m_targetSpeed = target;
      playerBit = 1 << bike->m_entry->m_playerIndex;
      if (mask & playerBit) {
        if (bike->m_driveFlags & DRIVE_SLOWED) {
          if (KMH(90) < bike->m_speed) {
            bike->m_speed -= (bike->m_speed - KMH(90)) >> 2;
          } else {
            bike->m_speed = KMH(90);
          }
          bike->m_targetSpeed = bike->m_speed;
          a = bike->m_velocity;
          pa->Normalize();
          pb->SetMul(bike->m_speed, *pa);
          pc->SetDiv(*pb, ONE);
          bike->m_velocity.Set(c);
        } else if (!bike->m_hit) {
          int k;
          int speedGap;

          bike->Slope(&k, track);
          speedGap = target - bike->m_speed;
          if (k >= 0) {
            int c;

            k = (bike->m_slopeAccel + k) >> 1;
            c = bike->m_slopeAccel;
            if (k < c) {
              int e = c - k;

              if (e > 0x7000) {
                e = 0x7000;
              }
              bike->m_slopeAccel = c - e;
            } else {
              int e = k - c;

              if (e > 0x7000) {
                e = 0x7000;
              }
              bike->m_slopeAccel = c + e;
            }
          } else {
            bike->m_slopeAccel = k;
          }
          if (bike->m_speed < target) {
            int a;

            bike->Accel(bike->m_maxSpeed);
            a = bike->m_decel + bike->m_slopeAccel;
            bike->m_speed +=
                (((bike->m_accelNow - a) * bike->m_avoidSpeed >> 12) + a) *
                bike->m_dt / ONE;
            if (target < bike->m_speed) {
              bike->m_speed = target;
            }
          } else {
            int a = bike->m_decel + bike->m_slopeAccel;

            if (-speedGap < METRES_PER_SECOND(0.25)) {
              a >>= 2;
            } else if (-speedGap < METRES_PER_SECOND(0.5)) {
              a >>= 1;
            }
            bike->m_speed += a * bike->m_dt / ONE;
            if (bike->m_speed < 0) {
              bike->m_speed = 0;
            }
          }
        }
      } else {
        bike->m_speed += -(bike->m_dt << 14) / ONE;
        if (bike->m_speed < METRES_PER_SECOND(1)) {
          bike->m_speed = 0;
        }
      }
    }
    bike = bike->m_racePos.m_next->AiBike();
  } while (bike->m_entry->Kind() == two && own != bike->m_entry);
}

// The point after (*s, *pt) on the track: the section's end goes back to its
// start, or from a side section to where it joins the main one. An inline, not
// a macro: each step's section address is then computed afresh from *s (sll,
// addu, sll, addu), where a macro's (s << 2) was one expression that PRE kept
// in a register of its own, set to 0 with s. secs[*s] read with no pointer to
// it: the address is then s * 20 + secs, as the original's (&secs[*s] gives
// secs first)
inline void TrackGateList::NextGate(int *s, int *pt) {
  if (++*pt >= this[*s].m_count) {
    *pt = 0;
    if (*s) {
      *pt = this[*s].m_rejoin;
      *s = 0;
    }
  }
}

// NextGate for the stop search, stepping from q, the copy of the point the loop
// carries (pinned to $a0, see the search). The section's address written as
// integers with the offset first: &secs[*s] through a pointer gives secs + s *
// 20 (addu $v0, $a2, $v0), the original's is s * 20 + secs (addu $v0, $v0,
// $a2), shared by the count's and the rejoin's loads
inline void TrackGateList::NextGateFrom(int *s, int *pt, int q) {
  TrackGateList *e =
      (TrackGateList *)(*s * (int)sizeof(TrackGateList) + (int)this);

  *pt = q + 1;
  if (*pt >= e->m_count) {
    *pt = 0;
    if (*s) {
      *pt = e->m_rejoin;
      *s = 0;
    }
  }
}

// A drift eased back to 0 by d (by reference: read again in each branch, as
// the original; by value its load comes first)
static inline void Decay(long &v, const long &d) {
  if (v > 0) {
    if ((v -= abs(d)) < 0) {
      v = 0;
    }
  } else if (v < 0) {
    if ((v += abs(d)) > 0) {
      v = 0;
    }
  }
}

// Matched over groups D31-D44b (docs/matching/issue-43-langimg-chunk42.md): the
// steps through the NextGate inlines; the stop search as an if and a do-while,
// its point copy pinned (above); r1's and r2's flags read once before mode 2's
// tests and its bound worked on in place; big declared after pf (its spill
// slot, 0x84, goes by pseudo number); the copy of the first gate into d on &d;
// sn = s and pn = pt after &secs[s] is taken (else CSE makes sn the head and
// PRE shares s << 2); sn's offset read before s's in the lane's height; >>=
// in each arm of p164's block
/* Each AI bike of the run from this one steered along its lane of the track:
 * towards the points ahead, its speed from their records, kept off the track's
 * sides, then moved. */
void MotoAi::Steer(MotoAi *bike, CModuleMr3 *module) {
  RaceEntry *own = bike->m_entry;

  do {
    Track *track = module->m_track;

    if (track->HasGates()) {
      bike->m_lastDir.Set(bike->m_dir);
      if (bike->m_speed > 0) {
        Vector3 a, b, c, d, e;
        int p2 = bike->m_racePos.m_pt2;
        int frac = bike->m_racePos.m_frac;
        int lane = bike->m_racePos.m_lane;
        int pt; // copied from p2 after mode 2's tests (see above)
        int s;
        TrackGateList *secs;
        int sn;
        int pn;

        if (bike->m_discipline == RaceSettings::DISCIPLINE_SUPERCROSS) {
          TrackLine *r1 = &track->m_lists[bike->m_racePos.m_sec1]
                               .m_lines[lane][bike->m_racePos.m_pt1];
          TrackLine *r2 =
              &track->m_lists[bike->m_racePos.m_sec2].m_lines[lane][p2];
          int f1 = r1->m_flags;
          int f2 = r2->m_flags;

          if (bike->m_jump) {
            if (f2 & 0x80) { // the line's bit 7: a jump's gate
              bike->m_jump = JUMP_ENDED;
              bike->m_justLanded = 0;
              bike->m_takeoff = 0;
              bike->m_unused36C = 1;
              bike->m_airPitch = bike->m_pitch;
            } else {
              bike->m_justLanded = 0;
              bike->m_takeoff = 0;
            }
          } else if (!(f2 & 0x80) && (f1 & 0x80) && bike->m_jumpGate != p2 &&
                     !(bike->m_driveFlags & DRIVE_NO_JUMP)) {
            // The bound worked on in place in one local, as the original keeps
            // it in r2's $a1; the * 3200 written as GCC splits it (* 25, << 7),
            // so the shift's result lands there too
            int lim = r2->m_height;
            int e1 = r1->m_height;

            lim -= e1;
            lim <<= 11;
            lim *= frac;
            lim >>= 12;
            lim += e1 << 11;
            lim *= 25;
            lim <<= 7;
            lim >>= 12;

            if (bike->m_moveSpeed >= lim) {
              bike->m_takeoff = 1;
              bike->m_jump = JUMP_FLYING;
              bike->m_easeAirPitch = 1;
              bike->m_easeAirYaw = 1;
              bike->m_jumpGate = p2;
              bike->m_onGround = 0;
              bike->m_landFrames = 0;
              bike->m_groundEvent = GROUND_JUMPED;
            }
          }
        }
        pt = p2;
        s = bike->m_racePos.m_sec2;
        b.Set(track->m_lists[s].m_gates[pt].m_pos);
        a.Set(track->m_lists[bike->m_racePos.m_sec1]
                  .m_gates[bike->m_racePos.m_pt1]
                  .m_pos);
        d.SetDiff(a, b);
        d.Length();
        secs = track->m_lists;
        secs->NextGate(&s, &pt);
        if (bike->m_discipline == RaceSettings::DISCIPLINE_SUPERCROSS) {
          secs->NextGate(&s, &pt);
          secs->NextGate(&s, &pt);
        }
        if (bike->m_jump) {
          // The point's copy carried round the loop, set before the first test
          // and at the bottom (the original's addu $a0, $s3 in both branches'
          // slots, and addiu $s3, $a0, 1 in the step). A workaround: pn (set
          // again below before its use) copied from it too, which keeps GCSE's
          // copy propagation from stepping pt in place through q (found with
          // the permuter)
          int q = pn = pt;

          if (!(secs[s].m_lines[lane][pt].m_flags & 0x80)) {
            do {
              track->m_lists->NextGateFrom(&s, &pt, q);
              q = pt;
            } while (!(track->m_lists[s].m_lines[lane][pt].m_flags & 0x80));
          }
        }
        sn = s;
        pn = pt;
        secs->NextGate(&sn, &pn);
        b.Set(secs[s].m_gates[pt].m_pos);
        c.Set(track->m_lists[sn].m_gates[pn].m_pos);
        c -= b;
        c *= frac;
        c >>= 12;
        b += c;
        if (!bike->m_far) {
          int dot;
          int h;
          int hn;
          TrackGate *p;
          int lo;
          int hi;
          Vector3 *p164;
          Vector3 *p174;
          int l;

          d.Set(track->m_lists[bike->m_racePos.m_sec2]
                    .m_gates[bike->m_racePos.m_pt2]
                    .m_pos);
          d -= a;
          d *= frac;
          d >>= 12;
          d += a;
          e.vx = bike->m_racePos.m_n1.vz;
          e.vy = 0;
          e.vz = -bike->m_racePos.m_n1.vx;
          Vector3 f = bike->m_pos - d;
          dot = e.Dot(f);
          hn = track->m_lists[sn].m_lines[lane][pn].m_offset;
          h = track->m_lists[s].m_lines[lane][pt].m_offset;
          hn <<= 9;
          h <<= 9;
          h += (hn - h) * frac >> 12;
          if (bike->m_discipline == RaceSettings::DISCIPLINE_DRAGSTER) {
            h = (h + bike->m_laneOffset * 7);
            h >>= 3;
          } else if (bike->m_discipline ==
                     RaceSettings::DISCIPLINE_SUPERCROSS) {
            h = (h + bike->m_laneOffset * 3);
            h >>= 2;
          } else {
            h = (h + bike->m_laneOffset);
            h >>= 1;
          }
          bike->m_laneOffset = h;
          p = &track->m_lists[bike->m_racePos.m_sec1]
                   .m_gates[bike->m_racePos.m_pt1];
          lo = p->m_room << 8;
          hi = -(p->m_roomOther << 8);
          if (dot < lo && hi < dot) {
            int q1 = 0x1388000 / (dot - lo);
            int q2 = 0x1388000 / (dot - hi);

            h += q1 + q2;
            bike->m_sidePushOther.vx -= q2;
            bike->m_sidePush.vx -= q1;
          }
          if (!bike->m_jump) {
            bike->m_sideOffset = (bike->m_sideOffset + h * 3) >> 2;
          }
          e *= bike->m_sideOffset;
          e >>= 12;
          b += e;
          p164 = &bike->m_avoidEased;
          l = p164->Length();
          p174 = &bike->m_avoidPush;
          if (l < p174->Length()) {
            *p164 += *p174;
            *p164 >>= 1;
          } else {
            *p164 *= 7;
            *p164 += *p174;
            *p164 >>= 3;
          }
          b += *p164;
        } else {
          bike->m_laneOffset = 0;
          bike->m_avoidEased.Zero();
        }
        bike->m_aim.Set(b);
      }
      Vector3 a = bike->m_velocity * bike->m_dt / ONE;

      a += bike->m_avoidVel * bike->m_dt / ONE;
      Decay(bike->m_avoidVel.vx, bike->m_avoidVelDecay.vx);
      Decay(bike->m_avoidVel.vy, bike->m_avoidVelDecay.vy);
      Decay(bike->m_avoidVel.vz, bike->m_avoidVelDecay.vz);
      bike->m_prevLastPos.Set(bike->m_lastPos);
      bike->m_lastPos.Set(bike->m_pos);
      bike->m_pos += a;
    }
    bike = bike->m_racePos.m_next->AiBike();
  } while (bike->m_entry->Kind() == RaceEntry::KIND_AI && own != bike->m_entry);
}

// A rotation as a quaternion (chunk_67's Quat67)

extern short gAcosTable[]; // angles by cosine

// The bike's pitch: the angle of its last move from the vertical
// &move through a pointer: the original keeps it in $s0 for both calls. The
// index in a local of its own: written in the subscript, GCSE's PRE shares the
// table's %hi with the m_takeoff block's lookups (set before that test);
// through index, the read builds the table in $t1 after the 0x800 is added, as
// the original.
static inline int SlopeAngle(MotoAi *bike) {
  Vector3 move, up;
  Vector3 *pMove = &move;
  int index;

  pMove->SetDiff(bike->m_pos, bike->m_lastPos);
  if (move.vy < 0) {
    move.vy >>= 1;
  }
  pMove->Normalize();
  up.Set(0, ONE, 0);
  index = ((move.vx * up.vx + move.vy * up.vy) / ONE >> 1) + 0x800;
  return gAcosTable[index];
}

// The destinations used once (pb, pc, pd below) set in pointers before the call
// ahead of theirs: written in the call, loop.c puts the address (a pseudo used
// once) back into its use and it is rebuilt with addiu; with a call between, it
// is left alone and shares the hoisted register.
/* Each bike of the run from this one: its direction turned towards the track's
 * (its wheels' floor when in the air), its velocity from its speed, and its
 * matrix rebuilt from the direction and its lean. */
void MotoAi::Turn(MotoAi *bike, CModuleMr3 *module) {
  RaceEntry *own = bike->m_entry;

  do {
    Track *track = module->m_track;

    if (track->HasGates()) {
      Vector3 a, b, c;

      a = bike->m_aim;
      a -= bike->m_pos;
      a.SetLength(12);
      if (bike->m_landFrames) {
        // &b's pointer first: its hoisted register is set before &c's, as the
        // original
        Vector3 *pb = &b;

        c.SetDiv(bike->m_landDir, 0x10);
        pb->SetMul(c, bike->m_landFrames);
        a += *pb;
        a.SetLength(12);
        bike->m_landFrames--;
      }
      if (bike->m_speed > 0) {
        if (bike->m_onGround) {
          Vector3 d;

          if ((u32)(bike->m_discipline - RaceSettings::DISCIPLINE_MOTOCROSS) <
              2) {
            Vector3 u, w, f, s, n, up;

            u.Set(bike->m_rearPt);
            u.vy = bike->m_rearFloorY;
            w.Set(bike->m_frontPt);
            w.vy = bike->m_frontFloorY;
            s.SetDiff(w, u);
            f.Set(s);
            f.SetLength(12);
            up.Set(0, ONE, 0);
            s.SetCrossFix(f, up);
            n.SetCrossFix(s, f);
            d.SetCrossFix(a, n);
            a.SetCrossFix(n, d);
          } else {
            d.SetCrossFix(a, bike->m_floorUp);
            a.SetCrossFix(bike->m_floorUp, d);
          }
          a.SetLength(12);
          if (bike->m_jump) {
            b.vx = a.vx;
            b.vz = a.vz;
          } else {
            b.vx = (bike->m_lastTurnDir.vx * 3 + a.vx) / 4;
            b.vz = (bike->m_lastTurnDir.vz * 3 + a.vz) / 4;
          }
          if (bike->m_hitFrames > 0) {
            bike->m_hitFrames--;
            b.vy = (bike->m_lastTurnDir.vy * 7 + a.vy) / 8;
          } else if (bike->m_justLanded) {
            b.vy = (bike->m_lastTurnDir.vy + a.vy) / 2;
          } else {
            b.vy = (bike->m_lastTurnDir.vy * 3 + a.vy) / 4;
          }
          b.SetLength(12);
          if (!(bike->m_driveFlags & DRIVE_NO_TURN)) {
            bike->m_dir.Set(b);
          }
          bike->m_velHistory[bike->m_velNext].Set(bike->m_velocity);
          bike->m_velNext++;
          bike->m_velCount++;
          bike->m_velNext %= MOTO_AI_VEL_HISTORY;
        } else {
          int r;

          if (bike->m_takeoff) {
            int an;

            if (!bike->m_jump) {
              int n = bike->m_velCount;
              int best = bike->m_velHistory[0].vy;
              int k = 0;
              int i;

              if (n > MOTO_AI_VEL_HISTORY) {
                n = MOTO_AI_VEL_HISTORY;
              }
              for (i = 1; i < n; i++) {
                if (best < bike->m_velHistory[i].vy) {
                  best = bike->m_velHistory[i].vy;
                  k = i;
                }
              }
              bike->m_velocity.Set(bike->m_velHistory[k]);
              bike->m_velocity.vy =
                  bike->m_velocity.vy * bike->m_launchScale >> 12;
            }
            bike->m_launchVy = bike->m_velocity.vy;
            if (!bike->m_velocity.vy) {
              bike->m_launchVy = 1;
            }
            c = bike->m_lastTurnDir;
            c.vy = 0;
            an = c.Length();
            if (an > ONE) {
              an = ONE;
            }
            if (an < 0) {
              an = 0;
            }
            an = gAcosTable[(an + ONE) >> 1];
            bike->m_airPitch = -an;
            if (bike->m_lastTurnDir.vy < 0) {
              bike->m_airPitch = an;
            }
            bike->m_pitch = bike->m_airPitch;
            c.Set(a);
            c.vy = 0;
            c.Normalize();
            an = gAcosTable[(c.vz + ONE) >> 1];
            bike->m_airYaw = an;
            if (c.vx < 0) {
              bike->m_airYaw = -an;
            }
            bike->ClearPoints();
          }
          c.vx = bike->m_rot.m[0][0];
          c.vy = 0;
          c.vz = bike->m_rot.m[2][0];
          c.Normalize();
          r = SlopeAngle(bike) - DEGREES(90);
          if (bike->m_easeAirPitch) {
            // stored from v, then copied to r (the original's addu $s0, $v0)
            int v = (bike->m_pitch * 3 + r) >> 2;

            bike->m_pitch = v;
            bike->m_airPitch = v;
            r = v;
          }
          if (bike->m_easeAirYaw) {
            int v = (bike->m_yaw * 7 + bike->m_airYaw) / 8;

            bike->m_yaw = v;
            if (v == bike->m_airYaw) {
              bike->m_easeAirYaw = 0;
            } else {
              bike->m_airYaw = v;
            }
          }
          {
            Quaternion q;
            Vector3 h;

            q.FromAxis(&c, (short)r); // the angle as a short (sll, sra)
            h.vx = rcossin_tbl[bike->m_airYaw & 0xFFF][0];
            h.vy = 0;
            h.vz = rcossin_tbl[bike->m_airYaw & 0xFFF][1];
            if (!(bike->m_driveFlags & DRIVE_NO_TURN)) {
              q.Rotate(&bike->m_dir, &h);
            }
          }
          bike->m_pitch = r;
        }
        if (bike->m_speed > METRES_PER_SECOND(1)) {
          if (bike->m_driveFlags & DRIVE_NO_LEAN) {
            bike->m_lean >>= 1;
            if (bike->m_lean == -1) {
              bike->m_lean = 0;
            }
          } else {
            // the slope read alone and scaled in place (the original's lb and
            // sll in one register)
            int v = track->m_lists[bike->m_racePos.m_sec1]
                        .m_lines[bike->m_racePos.m_lane][bike->m_racePos.m_pt1]
                        .m_lean;

            v *= 8;
            v = (bike->m_lean * 2 + v) / 3;

            if (bike->m_driftYaw) {
              int s = bike->m_driftYaw << 12;
              int l = s >> 12;

              if (bike->m_discipline == RaceSettings::DISCIPLINE_SUPERCROSS) {
                l = s >> 13;
              }
              // one test, the original's two slts into one register
              int past = v > 0 ? v < l : l < v;

              if (past) {
                v = l;
              }
            }
            bike->m_lean = v;
          }
        }
      }
      if (bike->m_hit) {
        Vector3 d, e, w, f, s;
        Vector3 *pe;
        long k;

        b.vx = bike->m_lastTurnDir.vz;
        b.vy = 0;
        b.vz = -bike->m_lastTurnDir.vx;
        k = b.Dot(bike->m_velocity, 12);
        b.SetLength(12);
        d.SetMul(k, b);
        c.SetDiv(d, ONE);
        d.SetDiff(bike->m_velocity, c);
        if (bike->m_motorKind != MOTOR_ROAD) {
          Decay(k, FIXED(0.36));
        } else {
          Decay(k, FIXED(0.1));
        }
        // &e in a register set before the call: the original's addiu in its
        // delay slot
        pe = &e;
        w.SetMul(k, b);
        pe->SetDiv(w, ONE);
        c.Set(e);
        if (abs(k) < METRES_PER_SECOND(1)) {
          bike->m_hit = 0;
        }
        e.SetSum(d, c);
        bike->m_speed = e.Length();
        w = e;
        w.SetLength(12);
        s.SetMul(0x20, w);
        f.SetSum(s, bike->m_dir);
        f.SetLength(12);
        Vector3 o = bike->m_speed * f;
        s.SetDiv(o, ONE);
        e.Set(s);
        bike->m_velocity.Set(e);
      } else if (bike->m_onGround && !bike->m_justLanded) {
        Vector3 *pb = &b;

        c.SetMul(bike->m_dir, bike->m_speed >> 2);
        pb->SetDiv(c, 0x400);
        bike->m_velocity.Set(b);
      } else if (bike->m_takeoff) {
        if (!(bike->m_driveFlags & DRIVE_NO_TURN)) {
          Vector3 *pc = &c;

          b.SetDiff(bike->m_pos, bike->m_lastPos);
          b.Normalize();
          Vector3 d = b * (bike->m_speed >> 2);
          pc->SetDiv(d, 0x400);
          bike->m_takeoffVel.Set(c);
          bike->m_velocity.vx = bike->m_takeoffVel.vx;
          bike->m_velocity.vz = bike->m_takeoffVel.vz;
          if (bike->m_discipline == RaceSettings::DISCIPLINE_SUPERCROSS) {
            bike->m_takeoffVel.vy = bike->m_takeoffVel.vy * 3 / 2;
          }
          bike->m_touchedFloor = 0;
        } else {
          bike->m_takeoffVel.vy = 0;
        }
      } else if (bike->m_takeoffVel.vy) {
        if (bike->m_discipline == RaceSettings::DISCIPLINE_MOTOCROSS) {
          bike->m_takeoffVel >>= 2;
          bike->m_touchedFloor = 0;
          bike->m_velocity.vy += bike->m_takeoffVel.vy;
        } else if (bike->m_touchedFloor) {
          bike->m_takeoffVel >>= 1;
          bike->m_touchedFloor = 0;
          bike->m_velocity.vy += bike->m_takeoffVel.vy;
        } else {
          bike->m_touchedFloor = 0;
        }
      }
      // gravity, 14.7 m/s a second (0xEB32: not a whole FIXED)
      bike->m_velocity.vy -= bike->m_dt * 0xEB32 / ONE;
      bike->m_lastTurnDir.Set(bike->m_dir);
      bike->m_rot.m[0][2] = bike->m_dir.vx;
      bike->m_rot.m[1][2] = bike->m_dir.vy;
      bike->m_rot.m[2][2] = bike->m_dir.vz;
      b.vx = bike->m_dir.vz;
      b.vy = 0;
      b.vz = -bike->m_dir.vx;
      b.Normalize();
      bike->m_rot.m[0][0] = b.vx;
      bike->m_rot.m[1][0] = b.vy;
      bike->m_rot.m[2][0] = b.vz;
      {
        Vector3 d;

        // half the step from m_dir to m_lastDir (unused), written out: e's
        // address then shares the hoisted sp + 0x50, and its block ends so r
        // takes its slot
        {
          Vector3 *pd = &d;

          Vector3 e = bike->m_lastDir + bike->m_dir;
          pd->SetDiv(e, 2);
        }
        c.SetCrossFix(bike->m_dir, b);
        c.Normalize();
        bike->m_rot.m[0][1] = c.vx;
        bike->m_rot.m[1][1] = c.vy;
        bike->m_rot.m[2][1] = c.vz;
        {
          Matrix r, out;
          int i;
          int sn, cs;

          r.t[2] = 0;
          r.t[1] = 0;
          r.t[0] = 0;
          {
            int a = -bike->m_lean;

            if (a > 650) {
              a = 650;
            } else if (a < -650) {
              a = -650;
            }
          }
          i = (-bike->m_lean * 3 / 4) & 0xFFF;
          cs = rcossin_tbl[i][1];
          sn = rcossin_tbl[i][0];
          r.SetRotationZ(cs, sn);
          out.Compose(&bike->m_rot, &r);
          bike->m_rot = out;
        }
      }
    }
    bike = bike->m_racePos.m_next->AiBike();
  } while (bike->m_entry->Kind() == RaceEntry::KIND_AI && own != bike->m_entry);
}

void MotoAi::ClearPoints() {
  int i;

  m_velNext = 0;
  m_velCount = 0;
  for (i = 0; i < MOTO_AI_VEL_HISTORY; i++) {
    m_velHistory[i].vx = 0;
    m_velHistory[i].vy = 0;
    m_velHistory[i].vz = 0;
  }
}

void MotoAi::SetHitVelocity(Vector3 *vel, int crash) {

  m_velocity.Set(*vel);
  Vector3 step = m_velocity * m_dt / ONE;
  m_pos.Copy(m_lastPos + step);
  m_hit = 1;
  if (crash) {
    m_entry->m_crashAsk = RaceEntry::CRASH_THROWN;
  } else {
    m_hitFrames = MOTO_AI_HIT_FRAMES;
  }
}

/* The model's motion state reset. The two identical branches around the store
 * of 25 (the permuter's) are merged by cross-jumping, but end the scheduler's
 * block there: without them GCC sets 25 and -1 in $v1 before the stores through
 * 0x318's address (19 off). 0x164's address is taken right after the -1, as the
 * original's. */
void MotoAi::ResetMotion() {
  Vector3 *v;

  m_groundLevel = ONE;
  m_groundEvent = GROUND_NONE;
  m_groundRate = 0;
  m_lastGroundRate = 0;
  m_speed = 0;
  m_velocity.Zero();
  m_unused30C.Zero();
  m_unused318.Zero();
  if (this) {
    m_hitFrames = MOTO_AI_HIT_FRAMES;
  } else {
    m_hitFrames = MOTO_AI_HIT_FRAMES;
  }
  m_jumpGate = -1;
  v = &m_avoidEased;
  m_unused338 = 0;
  m_unused344 = 0;
  m_laneOffset = 0;
  m_unused354 = 0;
  m_unused350 = 0;
  m_takeoff = 0;
  m_justLanded = 0;
  m_landFrames = 0;
  m_touchedFloor = 0;
  m_takeoffVel.vy = 0;
  m_launchVy = 0;
  m_pitchMove = 0;
  m_pitchTurn = 0;
  m_jump = JUMP_NONE;
  m_slopeAccel = 0;
  m_accelNow = 0;
  m_airPitch = 0;
  m_pitchDrop = 0;
  m_driftYaw = 0;
  m_unused428 = 0;
  m_unused36C = 0;
  m_easeAirPitch = 0;
  m_easeAirYaw = 0;
  s_pressureMax = 0;
  m_targetSpeed = 0;
  m_behaviour = BEHAVIOUR_LINE;
  v->Zero();
  m_sideOffset = 0;
  m_driveFlags = 0;
}

/* Was chunk_43: the model's motion (docs/matching/issue-44-langimg-chunk43.md).
 */

void MotoAi::Crash() { m_entry->m_crashStart = 1; }

void MotoAi::PutBack() {
  m_sinceCrash = 0;
  UpdateMatrix();
  m_spinTime = 0;
  m_spin = 0;
  m_forwardSpeed = 0;
  m_accel = 0;
  MotoBase::ResetDrive(this);
}

void MotoAi::Bounce(Vector3 normal, int k) {
  Vector3 vel, dir, out, part, back;
  int dirDot, velDot, speed;

  normal.SetLength(12);
  vel = m_velocity;
  dir = m_velocity;
  dir.SetLength(12);
  dirDot = dir.Dot(normal, 12);
  velDot = vel.Dot(normal, 12);
  if (dirDot < -FIXED(0.995)) {
    Vector3 *pBack = &back;
    Vector3 *pPart = &part;

    pBack->SetNeg(vel);
    pPart->SetDiv(*pBack, 3);
  } else if (velDot > 0) {
    out.Set(vel);
    goto add;
  } else {
    out.Set(normal);
    out.MulFix(velDot);
    part.SetDiff(vel, out);
  }
  out.Set(part);
add:
  part = normal;
  out += part;
  speed = out.Length();
  if (m_topSpeed < speed) {
    speed = m_topSpeed;
    out.SetLength(12);
    out.Set(out.MulFix(speed));
  }
  m_speed = speed;
  m_velocity.Copy(out);
  m_spinTime = SECONDS(0.3);
  m_dir.Set(m_velocity);
  m_dir.SetLength(12);
  m_spin = 0;
  SetHitVelocity(&m_velocity, 0);
}

void MotoAi::Copy(MotoAi *source, CModuleMr3 *module) {
  RacePos *from = &source->m_racePos;
  RacePos *to = &m_racePos;
  int speed;

  m_pos.Set(source->m_pos);
  m_angles = source->m_angles; // the angles and their pad
  to->m_next = from->m_next;
  to->m_prev = from->m_prev;
  to->m_lastPrev = from->m_lastPrev;
  to->m_ahead = from->m_ahead;
  to->m_behind = from->m_behind;
  to->m_n1.Set(from->m_n1);
  to->m_n1Offset = from->m_n1Offset;
  to->m_s1 = from->m_s1;
  to->m_frac = from->m_frac;
  to->m_n2.Set(from->m_n2);
  to->m_n2Offset = from->m_n2Offset;
  to->m_s2 = from->m_s2;
  to->m_sec1 = from->m_sec1;
  to->m_pt1 = from->m_pt1;
  to->m_sec2 = from->m_sec2;
  to->m_pt2 = from->m_pt2;
  to->m_lastDist = from->m_lastDist;
  to->m_dist = from->m_dist;
  to->m_unused58 = from->m_unused58;
  to->m_lane = from->m_lane;
  to->m_place = from->m_place;
  to->m_groupRank = from->m_groupRank;
  to->m_placed = from->m_placed;
  SetRotationXYZ(&m_angles, &m_pos);
  MotoBase::CopyColl(source);
  Reset(module);
  UpdateMatrix();
  m_matp->Copy(m_rot);
  speed = source->m_moveSpeed;
  m_forwardSpeed = m_moveSpeed = m_speed = speed;
  m_velocity.Set(source->m_baseVelocity);
  m_takeoffVel.Set(m_velocity);
  m_unused30C.Zero();
  m_unused318.Zero();
}

/* Each bike of the run from this one: its lean from its turn, its drawn matrix
 * and position, its parts' angles, and whether it's slower than its section
 * allows. */
void MotoAi::Lean(MotoAi *bike, Track *track) {
  RaceEntry *own = bike->m_entry;

  do {
    if (bike->m_onGround) {
      int a = bike->m_lean;
      int v;

      if (a <= DEGREES(11.25)) {
        if (a < -DEGREES(11.25)) {
          v = -1;
        } else {
          v = 0;
        }
      } else {
        v = 1;
      }
      bike->m_steerDir = v;
    } else {
      bike->m_steerDir = 0;
    }
    if (s_drifts) {
      Vector3 t;
      int a, d;

      bike->m_matp = &bike->m_driftRot;
      t.vx = bike->m_avoidVel.vx + bike->m_velocity.vx;
      t.vy = 0;
      t.vz = bike->m_avoidVel.vz + bike->m_velocity.vz;
      t.Normalize();
      a = gAcosTable[(t.vz + ONE) >> 1];
      if (t.vx < 0) {
        a = -a;
      }
      d = a - bike->m_yaw;
      bike->m_yaw = a;
      if (!bike->m_far) {
        int l = bike->m_driftYaw;
        int k = 0;

        if (!(bike->m_driveFlags & DRIVE_NO_LEAN)) {
          if (d < -0x18) {
            k = -DEGREES(60);
          } else if (d > 0x18) {
            k = DEGREES(60);
          }
          l = (l * 7 + k) / 8;
        } else {
          l = (l << 10) >> 12;
        }
        if (bike->m_discipline != RaceSettings::DISCIPLINE_SUPERCROSS && l) {
          Matrix r, out;

          r.t[2] = 0;
          r.t[1] = 0;
          r.t[0] = 0;
          r.SetRotationY(l);
          out.Compose(&r, &bike->m_rot);
          bike->m_driftRot = out;
        } else {
          bike->m_driftRot = bike->m_rot;
        }
        bike->m_driftYaw = l;
        if (bike->m_driveFlags & DRIVE_NO_LEAN) {
          bike->m_yawOffset = 0;
        } else {
          bike->m_yawOffset = l;
        }
        goto done;
      }
    }
    *bike->m_matp = bike->m_rot;
  done:
    bike->KeepLast();
    bike->m_baseVelocity.Set(bike->m_velocity);
    {
      int v = bike->m_speed;

      bike->m_stepped = 1;
      bike->m_moveSpeed = v;
      bike->m_forwardSpeed = v;
    }
    bike->RevsFromSpeed();
    bike->UpdateVelocity();
    bike->m_angles.vx = -bike->m_dir.vy >> 2;
    bike->m_angles.vy = bike->m_yaw;
    bike->m_angles.vz = bike->m_lean;
    if (bike->m_onGround) {
      bike->m_pos.vy = bike->m_floorY;
    }
    {
      Vector3 p = bike->m_pos;

      if (!bike->m_far) {
        p.vy -= bike->m_pitchDrop;
      }
      bike->m_matp->SetTrans(p);
      if (bike->m_landFrames) {
        Matrix r = bike->m_rot;
        Vector3 q = p;
        Vector3 o, s;

        r.t[2] = 0;
        r.t[1] = 0;
        r.t[0] = 0;
        // Workaround: the original's dead `slti $v0, $v0, 0x9` after the subu
        // is a test whose two arms jump2 cross-jumped; the same multiply in
        // both arms gives it.
        {
          int n = bike->m_landFrames;
          int d = 8 - n;

          if (n < 9) {
            d *= 50;
          } else {
            d *= 50;
          }
          s.Set(0, d, 0);
        }
        r.Apply(&s, &o);
        q += o;
        bike->m_matp->SetTrans(q);
      }
      {
        SVector a;

        a.vx = (bike->m_frontWheelAngle << 12) / FIXED_TWO_PI;
        a.vy = 0;
        a.vz = 0;
        bike->m_entry->m_anim.m_chans[24].m_angles = a;
      }
      {
        SVector a;

        a.vx = (bike->m_frontWheelAngle << 12) / FIXED_TWO_PI;
        a.vy = 0;
        a.vz = 0;
        bike->m_entry->m_anim.m_chans[23].m_angles = a;
      }
      {
        Vector3 a;

        a.Set(0, 0, bike->m_pitchMove);
        bike->m_entry->m_anim.m_chans[22].m_offset.Set(a);
      }
      {
        SVector a;
        int x = bike->m_pitchTurn;

        a.vx = x;
        a.vy = 0;
        a.vz = 0;
        bike->m_entry->m_anim.m_chans[21].m_angles = a;
      }
    }
    bike->m_braking = 0;
    {
      // m_lineBase is copied into b before the first test (then its load and
      // m_lineScale's come first, as the original's), and r0 holds it and then
      // the first speed. Each line's point is taken as a pointer, then its
      // height: the original's addu operand order (row first) and the
      // registers after it.
      int k;
      int r0, b, v, v2;

      r0 = bike->m_lineBase;
      k = bike->m_lineScale;
      {
        TrackLine *l =
            &track->m_lists[bike->m_racePos.m_sec1]
                 .m_lines[bike->m_racePos.m_lane][bike->m_racePos.m_pt1];
        v = l->m_height << 11;
      }
      b = r0;
      if (b < v) {
        v = (k * ((v - b) >> 2) >> 10) + b;
      }
      // A workaround: $a0 clobbered while v is live, so global alloc doesn't
      // give v the $a0 of the row's byte it is shifted from (the original's v
      // is in $v1).
      CLOBBER_REG("$4");
      r0 = v;
      if (bike->m_discipline == RaceSettings::DISCIPLINE_DRAGSTER) {
        r0 <<= 1;
      }
      {
        TrackLine *l =
            &track->m_lists[bike->m_racePos.m_sec2]
                 .m_lines[bike->m_racePos.m_lane][bike->m_racePos.m_pt2];
        v2 = l->m_height << 11;
        if (b < v2) {
          v2 = (k * ((v2 - b) >> 2) >> 10) + b;
        }
        if (bike->m_discipline == RaceSettings::DISCIPLINE_DRAGSTER) {
          v2 <<= 1;
        }
        if (v2 < r0 && bike->m_speed >= r0 - KMH(72)) {
          bike->m_braking = 1;
        }
      }
    }
    bike->m_throttleHeld = bike->m_braking == 0;
    bike = (MotoAi *)bike->m_racePos.m_next->m_bike;
  } while (bike->m_entry->Kind() == RaceEntry::KIND_AI && own != bike->m_entry);
}

// Its acceleration at its speed (m_accelNow): from its setting (the start's,
// the slow one or m_accel0) at a stop down to a third of it at its top speed
void MotoAi::Accel(int max) {
  int top;

  if (m_starting) {
    int run = m_racePos.m_dist - m_racePos.m_lastDist;

    if (run >= 0 && run < m_startDist) {
      m_behaviour = BEHAVIOUR_START;
    } else {
      m_starting = 0;
    }
  }
  if (m_behaviour == BEHAVIOUR_START) {
    top = m_startAccel;
  } else if (m_driveFlags & (DRIVE_SLOW | DRIVE_PLAYER_PACE)) {
    top = s_slowAccel;
  } else {
    top = m_accel0;
  }
  if (max / 2 > m_speed) {
    int a = top * 4 / 3;

    m_accelNow = (-(a << 12) / max * m_speed >> 12) + a;
  } else {
    m_accelNow = ((-(top * 2) / 3 << 12) / max * m_speed >> 12) + top;
  }
  if (gGameState.m_cheats & (1 << GameState::CHEAT_SLOW_AI)) {
    m_accelNow /= 3;
  }
}

void MotoAi::Behave(MotoAi *bike, RaceEntry *entry, CModuleMr3 *module,
                    RaceSettings *settings, Track *track) {
  RaceEntry *own = bike->m_entry;
  MotoAi *lead = ((MotoAi *)track->m_ringFirst->m_bike);

  do {
    if (bike->m_racePos.m_place != -1) {
      if (track->m_finalStretch) {
        bike->m_behaviour = BEHAVIOUR_FINISHED;
        bike->m_target = 0;
      } else if (bike->m_behaviour == BEHAVIOUR_START) {
        int d = bike->m_racePos.m_dist - bike->m_racePos.m_lastDist;

        if (d < 0) {
          d += track->m_lapLength;
        }
        if (d >= bike->m_startDist) {
          bike->m_behaviour = BEHAVIOUR_LINE;
        }
      } else {
        RaceEntry *nb = bike->m_racePos.m_next;

        if (bike->m_behaviour == BEHAVIOUR_HELD) {
          if (track->Gap(&bike->m_racePos, &bike->m_target->m_racePos) < 0) {
            bike->m_behaviour = BEHAVIOUR_LINE;
            bike->m_target = 0;
          } else if (!bike->AtStop(track)) {
            bike->m_behaviour = BEHAVIOUR_FOLLOW_CLOSE;
          }
        } else if (nb->Kind() == RaceEntry::KIND_AI &&
                   (bike->m_discipline == RaceSettings::DISCIPLINE_SPEED ||
                    bike->m_discipline == RaceSettings::DISCIPLINE_DRAGSTER ||
                    bike->m_discipline == RaceSettings::DISCIPLINE_TRAFFIC)) {
          MotoAi *n = (MotoAi *)nb->m_bike;

          if (n->m_group < bike->m_group) {
            int d = track->Gap(&bike->m_racePos, &n->m_racePos);

            if (d < s_closeFollowGap && d > 0) {
              bike->m_behaviour = BEHAVIOUR_FOLLOW_CLOSE;
              bike->m_target = n;
            }
          }
        }
        if (bike->m_behaviour == BEHAVIOUR_FOLLOW_CLOSE &&
            bike->AtStop(track) &&
            track->Gap(&bike->m_racePos, &bike->m_target->m_racePos) <
                s_closeFollowGap) {
          bike->m_behaviour = BEHAVIOUR_HELD;
        }
        if (bike->m_behaviour != BEHAVIOUR_HELD &&
            bike->m_behaviour != BEHAVIOUR_START &&
            bike->m_behaviour != BEHAVIOUR_FOLLOW_CLOSE &&
            bike->m_behaviour != BEHAVIOUR_TRAFFIC_STOP) {
          bike->m_behaviour = BEHAVIOUR_LINE;
          bike->m_target = 0;
          if (bike->m_racePos.m_place < track->m_playerPlace ||
              track->m_playerPlace == -1) {
            if ((track->m_groupBehind + 1 == bike->m_group ||
                 (track->m_groupBehind == 0 && bike->m_group == 0)) &&
                bike->m_racePos.m_groupRank ==
                    track->m_groupSize[bike->m_group] - 1 &&
                s_breakGap <
                    track->Gap(&lead->m_racePos,
                               &track->m_groups[bike->m_group][0]->m_racePos)) {
              if (bike->m_breakTime > 0) {
                bike->m_behaviour = BEHAVIOUR_BREAK_AWAY;
                bike->m_target = lead;
                bike->m_breakTime -= gTimer.m_frameMs;
              }
            }
          } else if (bike->m_racePos.m_place == track->m_playerPlace + 1) {
            bike->m_behaviour = BEHAVIOUR_FOLLOW;
            bike->m_target = lead;
          }
        }
        if (bike->m_behaviour == BEHAVIOUR_LINE &&
            bike->m_racePos.m_groupRank + 1 <
                track->m_groupSize[bike->m_group]) {
          bike->m_behaviour = BEHAVIOUR_FOLLOW;
          bike->m_target =
              (((MotoAi *)track
                    ->m_groups[bike->m_group][bike->m_racePos.m_groupRank + 1])
                   ->m_entry)
                  ->AiBike();
        }
        {
          int k = track->m_rivalGroup;

          if (k == bike->m_group) {
            int i = bike->m_racePos.m_groupRank;
            int j = i + 1;

            if (i == 0 && j < track->m_groupSize[k]) {
              bike->m_behaviour = BEHAVIOUR_FOLLOW_CLOSE;
              bike->m_target =
                  ((MotoAi *)track->m_groups[k][j])->m_entry->AiBike();
            }
          }
        }
      }
    }
    bike->m_driveFlags = 0;
    switch (bike->m_behaviour) {
    case BEHAVIOUR_TRAFFIC_STOP:
      bike->m_behaviour = BEHAVIOUR_LINE;
      bike->m_driveFlags |= DRIVE_STOP;
      break;
    case BEHAVIOUR_START:
      bike->m_driveFlags |= DRIVE_NO_TURN;
      break;
    case BEHAVIOUR_PRESS:
      bike->m_driveFlags |= DRIVE_PLAYER_PACE;
      break;
    case BEHAVIOUR_FINISHED:
      bike->m_driveFlags |= DRIVE_SLOW;
      break;
    case BEHAVIOUR_BREAK_AWAY:
      bike->m_driveFlags |= DRIVE_HALF_LINE;
      break;
    case BEHAVIOUR_FOLLOW: {
      int d = track->Gap(&bike->m_racePos, &bike->m_target->m_racePos);

      if (s_followSlowGap < d) {
        bike->m_driveFlags |= DRIVE_SLOW;
      } else if (bike->m_target->m_entry->Kind() == 1) {
        bike->m_driveFlags = DRIVE_SLOW;
      } else if (s_followCapGap < d) {
        bike->m_driveFlags |= DRIVE_CAP_TARGET;
      } else {
        bike->m_driveFlags |= DRIVE_HALF_LINE;
      }
      break;
    }
    case BEHAVIOUR_FOLLOW_CLOSE: {
      int d = track->Gap(&bike->m_racePos, &bike->m_target->m_racePos);

      if (d <= s_closeFollowGap) {
        if (s_closeStopGap < d) {
          bike->m_driveFlags |= (DRIVE_CAP_TARGET | DRIVE_CLOSE);
        } else {
          bike->m_driveFlags |= (DRIVE_STOP | DRIVE_CLOSE);
        }
        break;
      }
    }
    case BEHAVIOUR_HELD:
      bike->m_driveFlags |= (DRIVE_SLOW | DRIVE_CLOSE);
      break;
    }
    s_pressureMax = 0;
    bike->m_pressure = 0;
    if (track->m_playerPlace != -1) {
      int k = bike->m_racePos.m_place - track->m_playerPlace;

      if (bike->m_racePos.m_place < track->m_playerPlace) {
        k = track->m_playerPlace - bike->m_racePos.m_place;
      }
      if (k == 1) {
        int d = track->Gap(&lead->m_racePos, &bike->m_racePos);

        if (s_pressMin < d && d < s_pressMax && bike->m_pressTime > 0) {
          int lim;

          bike->m_pressTime -= gTimer.m_frameMs;
          if (d > 0) {
            lim = s_pressMax;
          } else {
            lim = s_pressMin;
          }
          bike->m_pressure = (lim - d) / (lim >> 12);
        }
        if (bike->m_pressure > s_pressureMax) {
          s_pressureMax = bike->m_pressure;
        }
      }
    }
    if (s_pressureMax) {
      bike->m_behaviour = BEHAVIOUR_PRESS;
      bike->m_target = lead;
      bike->m_driveFlags |= DRIVE_PLAYER_PACE;
    }
    bike->m_surface = 0;
    if (bike->m_bodyColl->m_face) {
      bike->m_surface = bike->m_bodyColl->m_face->m_surface;
    }
    if (settings->m_discipline == RaceSettings::DISCIPLINE_SPEED) {
      u32 k = bike->m_surface;

      if (k != CollFace::SURFACE_TRACK && k != CollFace::SURFACE_KERB &&
          k != CollFace::SURFACE_SHADED &&
          k != CollFace::SURFACE_SHADED_LIGHT) {
        bike->m_driveFlags |= (DRIVE_HALF_LINE | DRIVE_SLOWED);
      }
    } else if (settings->m_discipline == RaceSettings::DISCIPLINE_MOTOCROSS) {
      u32 k = bike->m_surface;

      if (k != CollFace::SURFACE_TRACK && k != CollFace::SURFACE_SHADED &&
          k != CollFace::SURFACE_SHADED_LIGHT) {
        bike->m_driveFlags |= DRIVE_HALF_LINE;
      }
    } else if (settings->m_discipline == RaceSettings::DISCIPLINE_SUPERCROSS) {
      u32 k = bike->m_surface;

      if (k >= CollFace::SURFACE_LOOSE && k != CollFace::SURFACE_SHADED &&
          k != CollFace::SURFACE_SHADED_LIGHT && k != CollFace::SURFACE_KERB) {
        bike->m_driveFlags |= DRIVE_HALF_LINE;
      } else if (k == CollFace::SURFACE_KERB) {
        bike->m_driveFlags |= (DRIVE_NO_JUMP | DRIVE_NO_LEAN);
      }
    }
    bike = (MotoAi *)bike->m_racePos.m_next->m_bike;
  } while (bike->m_entry->Kind() == RaceEntry::KIND_AI && own != bike->m_entry);
}

// The first test inverted (its done = 1 placed last, as the original's), done =
// 1 before k = 0 (not cross-jumped with it), the bit tests as == 0 (not xori;
// bit 0 tested as the while's entry, not in the if), and own on the left of the
// loop's test.
void MotoAi::PickLane(MotoAi *bike, Track *track) {
  RaceEntry *own = bike->m_entry;

  do {
    int gap;

    gap = bike->m_playerGap = track->Gap(
        &bike->m_racePos, &((MotoAi *)track->m_ringFirst->m_bike)->m_racePos);
    bike->m_far = (s_nearMax < gap) | (gap < s_nearMin);
    bike->m_dt = (gTimer.m_frameMs << 12) / SECONDS(1);
    bike->m_frameMs = gTimer.m_frameMs;
    if (!bike->m_far) {
      int lane = bike->m_racePos.m_lane;
      MotoAi *next = (MotoAi *)bike->m_racePos.m_next->m_bike;
      int done = 0;

      if ((u32)(bike->m_discipline - RaceSettings::DISCIPLINE_MOTOCROSS) >= 2) {
        if (bike->m_behaviour == BEHAVIOUR_FOLLOW ||
            bike->m_behaviour == BEHAVIOUR_FOLLOW_CLOSE) {
          if (bike->m_target == next) {
            lane = next->m_racePos.m_lane;
            done = 1;
          }
        } else if (bike->m_behaviour == BEHAVIOUR_LINE ||
                   bike->m_behaviour == BEHAVIOUR_BREAK_AWAY) {
          TrackLine **rows = track->m_lists[bike->m_racePos.m_sec1].m_lines;

          if (abs((rows[lane][bike->m_racePos.m_pt1].m_offset -
                   rows[0][bike->m_racePos.m_pt1].m_offset)
                  << 9) < 0x1000) {
            done = 1;
            lane = 0;
          }
        }
      } else {
        done = 1;
      }
      if (!done) {
        int nextLane = next->m_racePos.m_lane;
        // Workarounds for the next model's mask: the row's index pinned to $v1,
        // and the lane kept live past its scaling, so local alloc doesn't tie
        // the two (the original's lane in $a2, the table and the scaled lane in
        // $a0).
        register int gate asm("$3") = next->m_racePos.m_pt1;
        int bits = track->m_lists[next->m_racePos.m_sec1]
                       .m_lines[nextLane][gate]
                       .m_flags;
        KEEP_LIVE(nextLane);
        bits &= 0x3F; // the lanes it may take, a bit each

        if (((bits >> lane) & 1) == 0 && bits) {
          lane = 0;
          while (((bits >> lane) & 1) == 0) {
            lane++;
          }
        }
      }
    }
    bike = (MotoAi *)bike->m_racePos.m_next->m_bike;
  } while ((int)(bike->m_entry->m_flags << 26) >> 27 == RaceEntry::KIND_AI &&
           own != bike->m_entry);
}

// The sums by value, no pointer returned (D88): one returning its pointer
// sets $v0, which keeps x, w's first copy's pointer out of $v0 in local alloc
// (the original's $v0)

// Matched in group D88 from D80c's 52 aligned; the shapes each pass found are
// in docs/matching (issue-44-langimg-chunk43.md, groups D14 to D88).

/* Each bike of the run from this one: the floor under it and its wheels, its
 * state on the ground, its height from the race's height map, a hit wall's
 * push, and its wheels' points from its turned matrix. */
void MotoAi::Ground(MotoAi *bike, CollSurface *surface, CModuleMr3 *module) {
  RaceEntry *own = bike->m_entry;

  do {
    Vector3 v;
    // The floor's and the first wheel's cell copy, one variable for both
    // (D80c): the copy is then kept apart from the cell in both blocks, as the
    // original's (c in $s2)
    CollFace *c;

    {
      CollFace *cell = 0;
      int k;

      v = bike->m_pos;
      k = surface->FindFace(&v, bike->m_bodyColl->m_face, 0);
      if (k != -1) {
        cell = &surface->m_faces[k];
      }
      c = cell;
      if (!c) {
        Vector3 *n = &bike->m_floorUp;

        bike->m_floorY = 0;
        bike->m_floorUp.vx = 0;
        n->vy = ONE;
        n->vz = 0;
      } else {
        CollPos *st;
        int y = c->Height(&v, &bike->m_floorUp);

        v.vy = y;
        bike->m_floorY = y;
        st = bike->m_bodyColl;
        st->m_lastFace = st->m_face;
        st->m_face = (CollFace *)c;
        st->m_pos.Set(v);
        bike->m_floorUp >>= 14;
      }
    }
    if (bike->m_discipline == RaceSettings::DISCIPLINE_SPEED ||
        bike->m_discipline == RaceSettings::DISCIPLINE_DRAGSTER ||
        bike->m_discipline == RaceSettings::DISCIPLINE_TRAFFIC) {
      bike->m_onGround = MotoBase::GROUND_BOTH;
    } else if (!bike->m_jump) {
      int was = bike->m_onGround;

      // vy on the left: the original loads it first
      if (!(bike->m_pos.vy > bike->m_floorY) ||
          ((bike->m_driveFlags & DRIVE_NO_JUMP) && was)) {
        bike->m_onGround = MotoBase::GROUND_BOTH;
      } else {
        bike->m_onGround = 0;
      }
      bike->m_takeoff = 0;
      bike->m_justLanded = 0;
      if (was) {
        if (!bike->m_onGround) {
          bike->m_takeoff = 1;
        }
      } else if (bike->m_onGround) {
        bike->m_justLanded = 1;
        bike->m_landFrames = 16;
        bike->m_landDir.Set(bike->m_dir);
        bike->m_touchedFloor = 0;
        bike->m_takeoffVel.vy = 0;
        bike->m_groundEvent = GROUND_LANDED;
      }
    } else if (!(bike->m_floorY < bike->m_pos.vy)) {
      bike->m_pos.vy = bike->m_floorY;
      bike->m_touchedFloor = 1;
    }
    if (bike->m_jump == JUMP_ENDED) {
      bike->m_jump = JUMP_NONE;
    }
    if (bike->m_onGround) {
      TrackBumps *h;
      u8 *p;
      int d;
      int kind;

      if (bike->m_unused36C) {
        bike->m_unused36C = 0;
      }
      // The cell's kind read into a variable first (D80c): the original's lb,
      // before the height map's pointer
      kind = bike->m_bodyColl->m_face->m_surface;
      h = module->m_bumps;
      p = h->m_maps[h->m_bySurface[kind & COLL_SURFACE_MASK] & 7];
      // pos set before the branch (D88): CSE folds vx's read into 0x64($s1),
      // but vz's stays through pos (in another block, combine can't fold it),
      // the original's $s2, set in the bnez's slot
      Vector3 *pos = &bike->m_pos;
      if (!p) {
        d = 0;
      } else {
        // x first, then z + x: the sum takes z's register, as the original's
        // (D88)
        int x = (pos->vx >> 9) & 0x3F;
        int z = (pos->vz >> 3) & 0xFC0;

        d = (p[z + x] - 0x80) << 2;
      }
      bike->m_pos.vy += d;
    }
    if (bike->m_bodyColl) {
      Vector3 n, p;
      int k;

      p.Set(bike->m_pos);
      k = bike->m_bodyColl->Move(&p);
      if (k >= 0) {
        bike->m_bodyColl->m_face->m_edgeParts[k].Direction(&n, 0x1A);
      }
      if (k != -1) {
        bike->Bounce(n, FIXED(0.4));
        bike->m_jump = JUMP_NONE;
      }
    }
    {
      Matrix f;
      // The first wheel's cell, set at the turn's end (D80c, D88): live across
      // x, w's block, it ranks under the copy and the wheel's other pseudos and
      // takes the original's $s3, which moves w, v, g, the 1 and ONE to the
      // original's $s4-$fp
      CollFace *cell;
      {
        int a = bike->m_groundEvent;
        int prev = bike->m_groundLevel;

        if (a) {
          if (a == 1) {
            bike->m_groundLevel = ONE;
          } else if (a == 2) {
            bike->m_groundLevel = 0;
          }
        }
        bike->m_lastGroundRate = bike->m_groundRate;
        bike->m_groundRate = ((bike->m_groundLevel - prev) << 12) / bike->m_dt;
      }
      {
        // The model's matrix from its three angles (0x29C about y, then 0x298
        // about x, 0x2A0 about z), written in place: its locals then take the
        // original's slots from 0x58
        {
          Matrix q, r;
          SVector e1;
          Matrix t;
          SVector e2;
          Matrix s;
          SVector e3;

          // Each angle read before its vector's stores (D88): sched1 then has
          // it, and the rotation's &r, ahead of the m_groundEvent block's and
          // the zeros' stores (the original's)
          {
            int y = bike->m_yaw;

            e1.vx = 0;
            e1.vy = y;
            e1.vz = 0;
          }
          r.RotationNoTrans(&e1);
          {
            int x = bike->m_pitch;

            e2.vx = x;
          }
          e2.vy = 0;
          e2.vz = 0;
          t.RotationNoTrans(&e2);
          q.ComposeLinear(&r, &t);
          *q.Trans() += *r.Trans();
          {
            int z = bike->m_lean;

            e3.vx = 0;
            e3.vy = 0;
            e3.vz = -z;
          }
          s.RotationNoTrans(&e3);
          f.ComposeLinear(&q, &s);
          // f.t through the accessor at both of its +=, no variable
          // (D80c): loop.c hoists and matches the two (the original's 0x3C
          // spilled at 0xF8, its pseudo made after q.t's, so its slot is after
          // q.t's 0xF4), and the Vector3::RotateGte's f.t before them stays
          // fresh. The first wheel's cell = 0 here, in the += call's delay slot
          // ($s3)
          cell = 0;
          *(f.Trans()) += *(q.Trans());
        }
        {
          Vector3 x, w;
          Vector3 *px;
          Vector3 *pw = &w;

          // w.vz through pw, as the original's `sw $t1, 0x8($s4)` (D78, D80b)
          w.vx = 0;
          w.vy = 0;
          pw->vz = FIXED(0.81);
          f.Apply(&w, f.Trans(), &x);
          px = &x;
          w.SetDiff(bike->m_pos, *px);
          // Both copies load x, y, z before their stores (D88), the original's
          bike->m_rearPt.Set(w);
          w.SetSum(bike->m_pos, *px);
          bike->m_frontPt.Set(w);
          // The wheels' floors in x, w's block, the second wheel's nested in
          // the first's, n before v: their locals then take the original's
          // slots (0x78-0xB4)
          {
            Vector3 n, v;
            int k;

            v = bike->m_rearPt;
            k = surface->FindFace(&v, bike->m_frontColl->m_face, 0);
            if (k != -1) {
              cell = &surface->m_faces[k];
            }
            c = cell;
            // The copy kept (D88): CSE would replace c with cell, and the
            // original keeps both ($s3, $s2)
            OPAQUE(c);
            if (!c) {
              // n.vy through a pointer: the original's hoisted &n
              Vector3 *pn = &n;

              n.vx = 0;
              pn->vy = ONE;
              n.vz = 0;
              bike->m_rearFloorY = 0;
            } else {
              CollPos *st;
              int y = c->Height(&v, &n);

              v.vy = y;
              bike->m_rearFloorY = y;
              st = bike->m_frontColl;
              st->m_lastFace = st->m_face;
              st->m_face = (CollFace *)c;
              st->m_pos.Set(v);
            }

            {
              CollFace *cell = 0;
              CollFace *c;
              Vector3 n, v;
              int k;

              v = bike->m_frontPt;
              k = surface->FindFace(&v, bike->m_rearColl->m_face, 0);
              if (k != -1) {
                cell = &surface->m_faces[k];
              }
              c = cell;
              if (!c) {
                Vector3 *pn = &n;

                n.vx = 0;
                pn->vy = ONE;
                n.vz = 0;
                bike->m_frontFloorY = 0;
              } else {
                CollPos *st;
                int y = c->Height(&v, &n);

                v.vy = y;
                bike->m_frontFloorY = y;
                st = bike->m_rearColl;
                st->m_lastFace = st->m_face;
                st->m_face = (CollFace *)c;
                st->m_pos.Set(v);
              }
            }
          }
        }
      }
    }
    bike = (MotoAi *)bike->m_racePos.m_next->m_bike;
  } while (bike->m_entry->Kind() == RaceEntry::KIND_AI && own != bike->m_entry);
}

int MotoAi::AtStop(Track *track) {
  return track->m_lists[m_racePos.m_sec1]
             .m_lines[m_racePos.m_lane][m_racePos.m_pt1]
             .m_flags != 0;
}

/* Was chunk_44's head (docs/matching/issue-45-langimg-chunk44.md). */

// The getter's call through WithBarAngle sets its argument before the sum and
// the halving, as the original; called directly, the move comes out last before
// the jal.
static inline int WithBarAngle(MotoAi *bike, int value, int *barAngle) {
  *barAngle = bike->GetBarAngle();
  return value;
}

/* The lean pass over the ring of the AI's bikes from bike: each one's wheels
 * turned by its speed (m_frontWheelRate, m_frontWheelAngle by m_dt), its
 * model's channel's z angle from m_barAngle (a quarter of the turn eased in,
 * MotoBase::GetSteerAngle to MotoBase::SetBarAngle), and its three lean targets
 * eased in a quarter of the way (set at once when m_justLanded is). */
void MotoAi::Wheels(MotoAi *bike) {
  RaceEntry *first = bike->m_entry;

  do {
    if (!bike->m_far) {
      int r = (bike->m_speed << 12) / FIXED(0.4);
      int s5, s4, s3;

      bike->m_frontWheelRate = r;
      bike->m_frontWheelAngle += r * bike->m_dt / ONE;
      if (bike->m_onGround) {
        int d = bike->m_dir.vy - bike->m_lastDir.vy;
        int st;

        s5 = -(d * 600) >> 12;
        if (s5 < -50) {
          s5 = -50;
        } else if (s5 > 40) {
          s5 = 40;
        }
        s4 = (d << 12) >> 12;
        if (s4 < -227) {
          s4 = -227;
        } else if (s4 > 341) {
          s4 = 341;
        }
        s3 = (d * 2000) >> 12;
        if (s3 < -1000) {
          s3 = -1000;
        } else if (s3 > 800) {
          s3 = 800;
        }
        st = bike->m_discipline;
        if (st != RaceSettings::DISCIPLINE_SPEED &&
            st != RaceSettings::DISCIPLINE_DRAGSTER &&
            st != RaceSettings::DISCIPLINE_TRAFFIC) {
          // A workaround: the turn pinned to the original's $a0, its product
          // built in a pseudo (pinned, it is built in $a0 throughout).
          register int a asm("$4");
          int p;
          int v;
          int w;
          SVector t;
          SVector *pt;

          if (st == RaceSettings::DISCIPLINE_SUPERCROSS) {
            p = bike->m_lean * 80;
          } else {
            p = bike->m_lean * 40;
          }
          a = p;
          if (bike->m_targetSpeed - bike->m_speed < 0) {
            a = -a;
          }
          {
            // A workaround: the quarter of a copy behind OPAQUE, rounded by
            // hand. a / 4 of the pinned turn drops the original's copy into
            // $v0, and a2 / 4 puts the copy in $v1.
            int a2 = a;

            OPAQUE(a2);
            v = a2 >= 0 ? a2 >> 2 : (a2 + 3) >> 2;
          }
          {
            // A workaround: the negation pinned to $a0 and the clamp to $v1,
            // copied into v in the next test's delay slot (as pseudos both
            // prefer $v1/$a1).
            register int n asm("$4") = -v;
            register int c asm("$3") = n < -ONE ? -ONE : n > ONE ? ONE : n;
            v = c;
          }
          if (st == 2) {
            int f = ONE - bike->m_speed / 30;

            if (f < 0) {
              f = 0;
            }
            v = v * f / ONE;
          }
          v = WithBarAngle(
              bike, (bike->GetSteerAngle() + v * FIXED(0.7) / ONE) / 2, &w);
          bike->SetBarAngle((v + w) / 2);
          bike->SetSteerAngle(v);
          {
            // The clamped bar angle, then its z angle in the same variable (the
            // original's $v1 for both)
            int c = w < -FIXED(0.7)  ? -FIXED(0.7)
                    : w > FIXED(0.7) ? FIXED(0.7)
                                     : w;
            pt = &t;
            t.vx = 0;
            pt->vy = 0;
            {
              int q = c << 12;
              c = q / FIXED_TWO_PI;
              pt->vz = c;
            }
          }
          bike->m_entry->m_anim.m_chans[1].m_angles = t;
        }
      } else {
        s5 = 40;
        s4 = -227;
        s3 = -1000;
      }
      if (bike->m_justLanded) {
        bike->m_pitchMove = s5;
        bike->m_pitchTurn = s4;
        bike->m_pitchDrop = s3;
      } else {
        bike->m_pitchMove = (bike->m_pitchMove * 3 + s5) / 4;
        bike->m_pitchTurn = (bike->m_pitchTurn * 3 + s4) / 4;
        bike->m_pitchDrop = (bike->m_pitchDrop * 3 + s3) / 4;
      }
    }
    bike = ((MotoAi *)bike->m_racePos.m_next->m_bike);
  } while (((bike->m_entry->m_flags << 26) >> 27) == 2 &&
           first != bike->m_entry);
}

/* The file's data (0x800C7684): the class's vtable. */
// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
