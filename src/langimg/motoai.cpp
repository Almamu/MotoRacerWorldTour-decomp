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
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libgte.h>
#include <stdlib.h>

/* The game's code built with GCC 2.91.66: the AI's bike, motobase.h's MotoAi,
 * on chunk_41's MotoBase (docs/source_files.md). One original file: chunk_41's
 * tail (from the constructor, 0x80064340), the old chunk_42 and chunk_43 and
 * chunk_44's head, to this file's copy of MatRotationSV (an inline, written at
 * the end of the file; chunk_41 ends with its own). Its data is the class's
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

// A vector turned by m, and moved: one call each, so their address arguments
// are rebuilt at each call (MotoBase::PlaceColl)
static inline void RotateVec(Matrix *m, Vector3 *w, Vector3 *v) {
  m->Rotate(w, v);
}

static inline void AddVec(Vector3 *v, Vector3 *t) { *v += *t; }

/* The constructor: the base's, the vtable, eight elements with empty
 * constructors, its fields. */
MotoAi::MotoAi() {
  Vector3 *v;
  SVECTOR *w;
  u8 *q;
  int j;

  q = (u8 *)this;
  j = 7;
  do {
    q += 4;
  } while (--j != -1);
  v = &m_pos;
  w = &m_angles;
  m_human = 0;
  m_unused5A = 0;
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
  w->vx = 0;
  w->vy = 0;
  w->vz = 0;
  UpdateMatrix();
  s_drifts = 0;
}

MotoAi::~MotoAi() {}

// A rotation matrix from three angles, its translation cleared
static inline void RotationNoTrans(Matrix *m, SVECTOR *a, int x, int y, int z) {
  SVecSet(a, x, y, z);
  m->Rotation(a);
  m->t[2] = 0;
  m->t[1] = 0;
  m->t[0] = 0;
}

// File-static, as SlopeAngle and WithBarAngle: MotoAi's vtable is this file's,
// and GCC 2.91 writes an inline method of it out of line here (a copy the
// original doesn't have)
static inline void RotFromAngles(MotoAi *o) {
  Matrix m1;
  Matrix m2;
  Matrix m3;
  SVECTOR a;
  Matrix m4;
  SVECTOR b;
  Matrix m5;
  SVECTOR c;
  SVECTOR *p = &o->m_angles;

  o->m_pitch = p->vx;
  o->m_yaw = p->vy;
  o->m_lean = p->vz;
  RotationNoTrans(&m3, &a, 0, o->m_yaw, 0);
  RotationNoTrans(&m4, &b, -o->m_pitch, 0, 0);
  m3.Mul(&m4, &m2);
  ((Vector3 *)m4.t)->RotateGte((Vector3 *)m2.t);
  *(m2.Trans()) += *((Vector3 *)m3.t);
  RotationNoTrans(&m5, &c, 0, 0, -o->m_lean);
  m2.Mul(&m5, &m1);
  ((Vector3 *)m5.t)->RotateGte((Vector3 *)m1.t);
  *((Vector3 *)m1.t) += *(m2.Trans());
  o->m_rot = m1;
}

/* The matrix from the angles (y, then x, then z), the forward vector through
 * it, the positions kept. */
void MotoAi::UpdateMatrix() {
  RotFromAngles(this);
  {
    Vector3 out;
    Vector3 v;
    Matrix *m = &m_rot;
    Vector3 *po = &out;

    v.Set(0, 0, 0x1000);
    m->Rotate(&v, po);
    *po += *(m_rot.Trans());
    m_lastTurnDir.Set(*po);
    m_dir.Set(m_lastTurnDir);
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->SetTrans(m_pos);
    m_prevLastPos.Set(m_lastPos);
    m_lastPos.Set(m_pos);
  }
}

/* The model's reset: its motion state (chunk_42's MotoAi::ResetMotion's stores
 * and more), its state on the floor, its lane from the race's kind and its
 * index. The -1 for 0x400 is stored last before the matrices (the original sets
 * it in $v1 above the stores through 0x318's address), and CollPos::Move
 * returns an int (0x220's reload after it in $v1). */
void MotoAi::Reset(CModuleMr3 *g) {
  Matrix *m;

  MotoBase::Reset();
  ClearPoints();
  m_groundEvent = GROUND_NONE;
  m_groundRate = 0;
  m_lastGroundRate = 0;
  m_groundLevel = 0x1000;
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
  m = &m_rot;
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
  m->Identity();
  m->t[0] = m->t[1] = m->t[2] = 0;
  m_dir.SetAll(0);
  m_lastDir.SetAll(0);
  m_lastTurnDir.SetAll(0);
  m_floorY = 0;
  m_floorUp.SetAll(0);
  m_slopeAccel = 0;
  m_accelNow = 0;
  m_airPitch = 0;
  m_playerGap = 0;
  m_aim.Set(RacePos::UNSET, RacePos::UNSET, RacePos::UNSET);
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
  m_breakTime = m_breakSecs * 1000;
  m_pressTime = m_pressSecs * 1000;
  m_hit = 0;
  if (m_bodyColl) {
    Vector3 p;

    m_bodyColl->m_face = 0;
    m_bodyColl->m_lastFace = 0;
    m_bodyColl->m_pos.Set(m_pos);
    p = m_pos;
    m_bodyColl->Move(&p);
    if (m_bodyColl->m_face) {
      m_pos.vy = m_bodyColl->m_face->Height(&p, 0);
    }
  }
  m_behaviour = BEHAVIOUR_START;
  m_starting = 1;
  if (g->m_track->m_startLines && m_entry) {
    if (m_raceState == RaceSettings::DISCIPLINE_SPEED ||
        m_raceState == RaceSettings::DISCIPLINE_DRAGSTER ||
        m_raceState == RaceSettings::DISCIPLINE_TRAFFIC) {
      switch (g->m_track->m_startLines) {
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
        m_racePos.m_lane = (m_entry->m_grid + 1) % g->m_track->m_startLines;
        break;
      }
    } else {
      switch (g->m_track->m_startLines) {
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
        m_racePos.m_lane = m_entry->m_grid % g->m_track->m_startLines;
        break;
      }
    }
  }
  m_avoidEased.Zero();
  m_sideOffset = 0;
  m_target = 0;
  m_driveFlags = 0;
  {
    int k = m_entry->m_info->m_category;

    if (k > 0) {
      if (k < 5) {
        m_motorKind = 1;
      } else if (k < 7) {
        m_motorKind = 0;
      }
    }
  }
}

void MotoAi::Setup(CModuleMr3 *g, RaceEntry *b, int k) {
  int f, h, top;

  if (b->m_info->m_category == 5) {
    m_unused334 = 700;
  } else {
    m_unused334 = 350;
  }
  switch (gGameState.m_difficulty) {
  case 0:
    f = g->m_track->m_aiSkill[0] + gGameState.m_aiSkill;
    break;
  case 1:
    f = g->m_track->m_aiSkill[1] + gGameState.m_aiSkill;
    break;
  default:
    f = g->m_track->m_aiSkill[2] + gGameState.m_aiSkill;
    break;
  }
  if (f < 0x199) {
    f = 0x199;
  }
  h = 0x2000 - f;
  m_accel0 = MULSHIFT(g->m_aiTunings[k].m_accel0, f, 12);
  m_decel = g->m_aiTunings[k].m_decel;
  m_launchScale = MULSHIFT(g->m_aiTunings[k].m_launchScale, f, 12);
  m_lineScale = MULSHIFT(g->m_aiTunings[k].m_lineScale, f, 12);
  top = MULSHIFT(g->m_aiTunings[k].m_maxSpeed, f, 12);
  m_maxSpeed = top;
  m_lineBase = g->m_aiTunings[k].m_lineBase;
  m_group = g->m_aiTunings[k].m_group;
  m_breakSecs = MULSHIFT(g->m_aiTunings[k].m_breakSecs, h, 12);
  m_pressSecs = MULSHIFT(g->m_aiTunings[k].m_pressSecs, h, 12);
  m_behindBoost = MULSHIFT(g->m_aiTunings[k].m_behindBoost, f, 12);
  m_aheadBoost = MULSHIFT(g->m_aiTunings[k].m_aheadBoost, f, 12);
  m_startAccel = MULSHIFT(g->m_aiTunings[k].m_startAccel, f, 12);
  m_startDist = g->m_aiTunings[k].m_startDist;
  m_topSpeed = top;
  s_slowMaxSpeed = MULSHIFT(g->m_track->m_aiSlowMaxSpeed, f, 12);
  s_slowLineScale = MULSHIFT(g->m_track->m_aiSlowLineScale, f, 12);
  s_groupCount = g->m_track->m_groupCount;
  s_followCapGap = g->m_track->m_aiFollowCapGap;
  s_followSlowGap = g->m_track->m_aiFollowSlowGap;
  s_closeStopGap = g->m_track->m_aiCloseStopGap;
  s_closeFollowGap = g->m_track->m_aiCloseFollowGap;
  s_breakGap = MULSHIFT(g->m_track->m_aiBreakGap, h, 12);
  s_slowAccel = MULSHIFT(g->m_track->m_aiSlowAccel, f, 12);
  s_followMargin = g->m_track->m_aiFollowMargin;
  s_track15C = g->m_track->m_aiUnused15C;
  s_nearMax = g->m_track->m_aiNearMax;
  s_nearMin = g->m_track->m_aiNearMin;
  s_pressMax = MULSHIFT(g->m_track->m_aiPressMax, f, 12);
  s_pressMin = MULSHIFT(g->m_track->m_aiPressMin, f, 12);
  s_track170 = MULSHIFT(g->m_track->m_aiUnused170, f, 12);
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
    int r = g->m_race->m_settings->m_discipline;

    m_settings = k;
    m_raceState = r;
  }
}

int MotoAi::LineSpeed(int i, int j, int k, int s, int max, Track *t) {
  TrackLine *l = &t->m_lists[i].m_lines[k][j];
  int v = l->m_height << 11;
  int b = m_lineBase;
  int r;

  if (b < v) {
    v = (s * ((v - b) >> 2) >> 10) + b;
  }
  r = v;
  if (m_raceState == RaceSettings::DISCIPLINE_DRAGSTER) {
    r <<= 1;
  }
  if (m_driveFlags & DRIVE_HALF_LINE) {
    r >>= 1;
  }
  if (max < r) {
    r = max;
  }
  return r;
}

// A point of a section moved sideways to its lane
inline void TrackGateList::LanePoint(int i, int k, Vector3 *out, Vector3 *d) {
  out->Set(m_gates[i].m_pos);
  d->vx = rcossin_tbl[(m_gates[i].m_heading - 0x400) & 0xFFF][1];
  d->vy = 0;
  d->vz = rcossin_tbl[(m_gates[i].m_heading - 0x400) & 0xFFF][0];
  *d *= m_lines[k][i].m_offset << 9;
  *d >>= 12;
  *out += *d;
}

/* Two sections' lane points and their height difference over the distance. */
void MotoAi::Slope(int *out, Track *t) {
  if (out) {
    int i = m_racePos.m_pt1;
    int h0 = t->m_lists[m_racePos.m_sec1].m_lines[m_racePos.m_lane][i].m_height
             << 11;
    int h1 = t->m_lists[m_racePos.m_sec2]
                 .m_lines[m_racePos.m_lane][m_racePos.m_pt2]
                 .m_height
             << 11;
    Vector3 p, q, d;
    int k;

    if (h0 == h1) {
      *out = 0;
      return;
    }
    t->m_lists[m_racePos.m_sec1].LanePoint(i, m_racePos.m_lane, &p, &d);
    t->m_lists[m_racePos.m_sec2].LanePoint(m_racePos.m_pt2, m_racePos.m_lane,
                                           &q, &d);
    k = (h1 - h0) * ((h0 + h1) >> 1);
    d.SetDiff(q, p);
    k /= d.Length();
    *out = k;
    if (s_slowAccel < k) {
      *out = s_slowAccel;
    }
  }
}

/* Was chunk_42: more of a bike's model
 * (docs/matching/issue-43-langimg-chunk42.md). */

/* Each bike of the run from this one: its target speed from the track's
 * sections (or the leader's), then its speed towards it. */
void MotoAi::Speeds(MotoAi *m, int mask, Track *t) {
  Vector3 a, c, b;
  int two = 2;
  RaceEntry *own = m->m_entry;
  Vector3 *pa = &a, *pc = &c, *pb = &b;

  do {
    if (t->m_enabled) {
      int s;
      int bit;

      if (m->m_driveFlags & DRIVE_STOP) {
        s = 0;
      } else {
        int s1, s2;

        s1 = 0;
        s2 = 0;
        if ((m->m_driveFlags & (DRIVE_SLOW | DRIVE_PLAYER_PACE)) != two) {
          int v;

          s1 = m->LineSpeed(m->m_racePos.m_sec1, m->m_racePos.m_pt1,
                            m->m_racePos.m_lane, m->m_lineScale, m->m_maxSpeed,
                            t);
          v = m->LineSpeed(m->m_racePos.m_sec2, m->m_racePos.m_pt2,
                           m->m_racePos.m_lane, m->m_lineScale, m->m_maxSpeed,
                           t);
          s1 += (v - s1) * m->m_racePos.m_frac >> 12;
        }
        if (m->m_driveFlags & (DRIVE_SLOW | DRIVE_PLAYER_PACE)) {
          int v;

          s2 = m->LineSpeed(m->m_racePos.m_sec1, m->m_racePos.m_pt1,
                            m->m_racePos.m_lane, s_slowLineScale,
                            s_slowMaxSpeed, t);
          v = m->LineSpeed(m->m_racePos.m_sec2, m->m_racePos.m_pt2,
                           m->m_racePos.m_lane, s_slowLineScale, s_slowMaxSpeed,
                           t);
          s2 += (v - s2) * m->m_racePos.m_frac >> 12;
        }
        if (m->m_driveFlags & DRIVE_PLAYER_PACE) {
          int l = t->m_ringFirst->AiBike()->m_moveSpeed;
          int k = s_pressureMax >> 2;

          if (s1 < l) {
            if (m->m_racePos.m_place < t->m_playerPlace ||
                t->m_playerPlace == -1) {
              l += m->m_aheadBoost;
            } else {
              l += m->m_behindBoost;
            }
            s1 = (l * k + s1 * (0x400 - k)) >> 10;
          }
        } else if (s1 < s2) {
          s1 = s2;
        }
        if (m->m_driveFlags & DRIVE_CAP_TARGET) {
          int l = m->m_target->m_moveSpeed;

          if (l < s1) {
            s1 = l;
          }
        }
        if (m->m_driveFlags & DRIVE_TARGET_MARGIN) {
          int l = m->m_target->m_moveSpeed + s_followMargin;

          if (l < s1) {
            s1 = l;
          }
        }
        s = s1;
      }
      m->m_targetSpeed = s;
      bit = 1 << m->m_entry->m_playerIndex;
      if (mask & bit) {
        if (m->m_driveFlags & DRIVE_SLOWED) {
          if (0x19000 < m->m_speed) {
            m->m_speed -= (m->m_speed - 0x19000) >> 2;
          } else {
            m->m_speed = 0x19000;
          }
          m->m_targetSpeed = m->m_speed;
          a = m->m_velocity;
          pa->Normalize();
          pb->SetMul(m->m_speed, *pa);
          pc->SetDiv(*pb, 0x1000);
          m->m_velocity.Set(c);
        } else if (!m->m_hit) {
          int k;
          int d;

          m->Slope(&k, t);
          d = s - m->m_speed;
          if (k >= 0) {
            int c;

            k = (m->m_slopeAccel + k) >> 1;
            c = m->m_slopeAccel;
            if (k < c) {
              int e = c - k;

              if (e > 0x7000) {
                e = 0x7000;
              }
              m->m_slopeAccel = c - e;
            } else {
              int e = k - c;

              if (e > 0x7000) {
                e = 0x7000;
              }
              m->m_slopeAccel = c + e;
            }
          } else {
            m->m_slopeAccel = k;
          }
          if (m->m_speed < s) {
            int a;

            m->Accel(m->m_maxSpeed);
            a = m->m_decel + m->m_slopeAccel;
            m->m_speed += (((m->m_accelNow - a) * m->m_avoidSpeed >> 12) + a) *
                          m->m_dt / 4096;
            if (s < m->m_speed) {
              m->m_speed = s;
            }
          } else {
            int a = m->m_decel + m->m_slopeAccel;

            if (-d < 0x400) {
              a >>= 2;
            } else if (-d < 0x800) {
              a >>= 1;
            }
            m->m_speed += a * m->m_dt / 4096;
            if (m->m_speed < 0) {
              m->m_speed = 0;
            }
          }
        }
      } else {
        m->m_speed += -(m->m_dt << 14) / 4096;
        if (m->m_speed < 0x1000) {
          m->m_speed = 0;
        }
      }
    }
    m = m->m_racePos.m_next->AiBike();
  } while (m->m_entry->Kind() == two && own != m->m_entry);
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
// PRE shares s << 2); sn's offset read before s's in the lane's height; VecShr
// in each arm of p164's block
/* Each AI bike of the run from this one steered along its lane of the track:
 * towards the points ahead, its speed from their records, kept off the track's
 * sides, then moved. */
void MotoAi::Steer(MotoAi *m, CModuleMr3 *g) {
  RaceEntry *own = m->m_entry;

  do {
    Track *t = g->m_track;

    if (t->HasGates()) {
      m->m_lastDir.Set(m->m_dir);
      if (m->m_speed > 0) {
        Vector3 a, b, c, d, e;
        int p2 = m->m_racePos.m_pt2;
        int frac = m->m_racePos.m_frac;
        int lane = m->m_racePos.m_lane;
        int pt; // copied from p2 after mode 2's tests (see above)
        int s;
        TrackGateList *secs;
        int sn;
        int pn;

        if (m->m_raceState == RaceSettings::DISCIPLINE_SUPERCROSS) {
          TrackLine *r1 = &t->m_lists[m->m_racePos.m_sec1]
                               .m_lines[lane][m->m_racePos.m_pt1];
          TrackLine *r2 = &t->m_lists[m->m_racePos.m_sec2].m_lines[lane][p2];
          int f1 = r1->m_flags;
          int f2 = r2->m_flags;

          if (m->m_jump) {
            if (f2 & 0x80) {
              m->m_jump = JUMP_ENDED;
              m->m_justLanded = 0;
              m->m_takeoff = 0;
              m->m_unused36C = 1;
              m->m_airPitch = m->m_pitch;
            } else {
              m->m_justLanded = 0;
              m->m_takeoff = 0;
            }
          } else if (!(f2 & 0x80) && (f1 & 0x80) && m->m_jumpGate != p2 &&
                     !(m->m_driveFlags & DRIVE_NO_JUMP)) {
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

            if (m->m_moveSpeed >= lim) {
              m->m_takeoff = 1;
              m->m_jump = JUMP_FLYING;
              m->m_easeAirPitch = 1;
              m->m_easeAirYaw = 1;
              m->m_jumpGate = p2;
              m->m_onGround = 0;
              m->m_landFrames = 0;
              m->m_groundEvent = GROUND_JUMPED;
            }
          }
        }
        pt = p2;
        s = m->m_racePos.m_sec2;
        b.Set(t->m_lists[s].m_gates[pt].m_pos);
        a.Set(
            t->m_lists[m->m_racePos.m_sec1].m_gates[m->m_racePos.m_pt1].m_pos);
        d.SetDiff(a, b);
        d.Length();
        secs = t->m_lists;
        secs->NextGate(&s, &pt);
        if (m->m_raceState == RaceSettings::DISCIPLINE_SUPERCROSS) {
          secs->NextGate(&s, &pt);
          secs->NextGate(&s, &pt);
        }
        if (m->m_jump) {
          // The point's copy carried round the loop, set before the first test
          // and at the bottom (the original's addu $a0, $s3 in both branches'
          // slots, and addiu $s3, $a0, 1 in the step). A workaround: pn (set
          // again below before its use) copied from it too, which keeps GCSE's
          // copy propagation from stepping pt in place through q (found with
          // the permuter)
          int q = pn = pt;

          if (!(secs[s].m_lines[lane][pt].m_flags & 0x80)) {
            do {
              t->m_lists->NextGateFrom(&s, &pt, q);
              q = pt;
            } while (!(t->m_lists[s].m_lines[lane][pt].m_flags & 0x80));
          }
        }
        sn = s;
        pn = pt;
        secs->NextGate(&sn, &pn);
        b.Set(secs[s].m_gates[pt].m_pos);
        c.Set(t->m_lists[sn].m_gates[pn].m_pos);
        c -= b;
        c *= frac;
        c >>= 12;
        b += c;
        if (!m->m_far) {
          int dot;
          int h;
          int hn;
          TrackGate *p;
          int lo;
          int hi;
          Vector3 *p164;
          Vector3 *p174;
          int l;

          d.Set(t->m_lists[m->m_racePos.m_sec2]
                    .m_gates[m->m_racePos.m_pt2]
                    .m_pos);
          d -= a;
          d *= frac;
          d >>= 12;
          d += a;
          e.vx = m->m_racePos.m_n1.vz;
          e.vy = 0;
          e.vz = -m->m_racePos.m_n1.vx;
          Vector3 f = m->m_pos - d;
          dot = e.Dot(f);
          hn = t->m_lists[sn].m_lines[lane][pn].m_offset;
          h = t->m_lists[s].m_lines[lane][pt].m_offset;
          hn <<= 9;
          h <<= 9;
          h += (hn - h) * frac >> 12;
          if (m->m_raceState == RaceSettings::DISCIPLINE_DRAGSTER) {
            h = (h + m->m_laneOffset * 7);
            h >>= 3;
          } else if (m->m_raceState == RaceSettings::DISCIPLINE_SUPERCROSS) {
            h = (h + m->m_laneOffset * 3);
            h >>= 2;
          } else {
            h = (h + m->m_laneOffset);
            h >>= 1;
          }
          m->m_laneOffset = h;
          p = &t->m_lists[m->m_racePos.m_sec1].m_gates[m->m_racePos.m_pt1];
          lo = p->m_room << 8;
          hi = -(p->m_roomOther << 8);
          if (dot < lo && hi < dot) {
            int q1 = 0x1388000 / (dot - lo);
            int q2 = 0x1388000 / (dot - hi);

            h += q1 + q2;
            m->m_sidePushOther.vx -= q2;
            m->m_sidePush.vx -= q1;
          }
          if (!m->m_jump) {
            m->m_sideOffset = (m->m_sideOffset + h * 3) >> 2;
          }
          e *= m->m_sideOffset;
          e >>= 12;
          b += e;
          p164 = &m->m_avoidEased;
          l = p164->Length();
          p174 = &m->m_avoidPush;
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
          m->m_laneOffset = 0;
          m->m_avoidEased.Zero();
        }
        m->m_aim.Set(b);
      }
      Vector3 a = m->m_velocity * m->m_dt / 0x1000;

      a += m->m_avoidVel * m->m_dt / 0x1000;
      Decay(m->m_avoidVel.vx, m->m_avoidVelDecay.vx);
      Decay(m->m_avoidVel.vy, m->m_avoidVelDecay.vy);
      Decay(m->m_avoidVel.vz, m->m_avoidVelDecay.vz);
      m->m_prevLastPos.Set(m->m_lastPos);
      m->m_lastPos.Set(m->m_pos);
      m->m_pos += a;
    }
    m = m->m_racePos.m_next->AiBike();
  } while (m->m_entry->Kind() == 2 && own != m->m_entry);
}

// A rotation as a quaternion (chunk_67's Quat67)

extern short gAcosTable[]; // angles by cosine

// The bike's pitch: the angle of its last move from the vertical
// &d through a pointer: the original keeps it in $s0 for both calls. The index
// in a local of its own: written in the subscript, GCSE's PRE shares the
// table's %hi with the m_takeoff block's lookups (set before that test);
// through i, the read builds the table in $t1 after the 0x800 is added, as the
// original.
static inline int SlopeAngle(MotoAi *m) {
  Vector3 d, e;
  Vector3 *pd = &d;
  int i;

  pd->SetDiff(m->m_pos, m->m_lastPos);
  if (d.vy < 0) {
    d.vy >>= 1;
  }
  pd->Normalize();
  e.Set(0, 0x1000, 0);
  i = ((d.vx * e.vx + d.vy * e.vy) / 4096 >> 1) + 0x800;
  return gAcosTable[i];
}

// r turned about z by the angle whose sine and cosine are sn and cs (the 0x1000
// stored through r, as the original)
static inline void SetRotZ(Matrix *r, int sn, int cs) {
  r->m[2][2] = 0x1000;
  r->m[2][0] = 0;
  r->m[0][2] = 0;
  r->m[2][1] = 0;
  r->m[1][2] = 0;
  r->m[1][1] = cs;
  r->m[0][0] = cs;
  r->m[0][1] = -sn;
  r->m[1][0] = sn;
}

// The destinations used once (pb, pc, pd below) set in pointers before the call
// ahead of theirs: written in the call, loop.c puts the address (a pseudo used
// once) back into its use and it is rebuilt with addiu; with a call between, it
// is left alone and shares the hoisted register.
/* Each bike of the run from this one: its direction turned towards the track's
 * (its wheels' floor when in the air), its velocity from its speed, and its
 * matrix rebuilt from the direction and its lean. */
void MotoAi::Turn(MotoAi *m, CModuleMr3 *g) {
  RaceEntry *own = m->m_entry;

  do {
    Track *t = g->m_track;

    if (t->HasGates()) {
      Vector3 a, b, c;

      a = m->m_aim;
      a -= m->m_pos;
      a.SetLength(12);
      if (m->m_landFrames) {
        // &b's pointer first: its hoisted register is set before &c's, as the
        // original
        Vector3 *pb = &b;

        c.SetDiv(m->m_landDir, 0x10);
        pb->SetMul(c, m->m_landFrames);
        a += *pb;
        a.SetLength(12);
        m->m_landFrames--;
      }
      if (m->m_speed > 0) {
        if (m->m_onGround) {
          Vector3 d;

          if ((u32)(m->m_raceState - RaceSettings::DISCIPLINE_MOTOCROSS) < 2) {
            Vector3 u, w, f, s, n, up;

            u.Set(m->m_rearPt);
            u.vy = m->m_rearFloorY;
            w.Set(m->m_frontPt);
            w.vy = m->m_frontFloorY;
            s.SetDiff(w, u);
            f.Set(s);
            f.SetLength(12);
            up.Set(0, 0x1000, 0);
            s.SetCrossFix(f, up);
            n.SetCrossFix(s, f);
            d.SetCrossFix(a, n);
            a.SetCrossFix(n, d);
          } else {
            d.SetCrossFix(a, m->m_floorUp);
            a.SetCrossFix(m->m_floorUp, d);
          }
          a.SetLength(12);
          if (m->m_jump) {
            b.vx = a.vx;
            b.vz = a.vz;
          } else {
            b.vx = (m->m_lastTurnDir.vx * 3 + a.vx) / 4;
            b.vz = (m->m_lastTurnDir.vz * 3 + a.vz) / 4;
          }
          if (m->m_hitFrames > 0) {
            m->m_hitFrames--;
            b.vy = (m->m_lastTurnDir.vy * 7 + a.vy) / 8;
          } else if (m->m_justLanded) {
            b.vy = (m->m_lastTurnDir.vy + a.vy) / 2;
          } else {
            b.vy = (m->m_lastTurnDir.vy * 3 + a.vy) / 4;
          }
          b.SetLength(12);
          if (!(m->m_driveFlags & DRIVE_NO_TURN)) {
            m->m_dir.Set(b);
          }
          m->m_velHistory[m->m_velNext].Set(m->m_velocity);
          m->m_velNext++;
          m->m_velCount++;
          m->m_velNext %= 8;
        } else {
          int r;

          if (m->m_takeoff) {
            int an;

            if (!m->m_jump) {
              int n = m->m_velCount;
              int best = m->m_velHistory[0].vy;
              int k = 0;
              int i;

              if (n > 8) {
                n = 8;
              }
              for (i = 1; i < n; i++) {
                if (best < m->m_velHistory[i].vy) {
                  best = m->m_velHistory[i].vy;
                  k = i;
                }
              }
              m->m_velocity.Set(m->m_velHistory[k]);
              m->m_velocity.vy = m->m_velocity.vy * m->m_launchScale >> 12;
            }
            m->m_launchVy = m->m_velocity.vy;
            if (!m->m_velocity.vy) {
              m->m_launchVy = 1;
            }
            c = m->m_lastTurnDir;
            c.vy = 0;
            an = c.Length();
            if (an > 0x1000) {
              an = 0x1000;
            }
            if (an < 0) {
              an = 0;
            }
            an = gAcosTable[(an + 0x1000) >> 1];
            m->m_airPitch = -an;
            if (m->m_lastTurnDir.vy < 0) {
              m->m_airPitch = an;
            }
            m->m_pitch = m->m_airPitch;
            c.Set(a);
            c.vy = 0;
            c.Normalize();
            an = gAcosTable[(c.vz + 0x1000) >> 1];
            m->m_airYaw = an;
            if (c.vx < 0) {
              m->m_airYaw = -an;
            }
            m->ClearPoints();
          }
          c.vx = m->m_rot.m[0][0];
          c.vy = 0;
          c.vz = m->m_rot.m[2][0];
          c.Normalize();
          r = SlopeAngle(m) - 0x400;
          if (m->m_easeAirPitch) {
            // stored from v, then copied to r (the original's addu $s0, $v0)
            int v = (m->m_pitch * 3 + r) >> 2;

            m->m_pitch = v;
            m->m_airPitch = v;
            r = v;
          }
          if (m->m_easeAirYaw) {
            int v = (m->m_yaw * 7 + m->m_airYaw) / 8;

            m->m_yaw = v;
            if (v == m->m_airYaw) {
              m->m_easeAirYaw = 0;
            } else {
              m->m_airYaw = v;
            }
          }
          {
            Quaternion q;
            Vector3 h;

            q.FromAxis(&c, (short)r); // the angle as a short (sll, sra)
            h.vx = rcossin_tbl[m->m_airYaw & 0xFFF][0];
            h.vy = 0;
            h.vz = rcossin_tbl[m->m_airYaw & 0xFFF][1];
            if (!(m->m_driveFlags & DRIVE_NO_TURN)) {
              q.Rotate(&m->m_dir, &h);
            }
          }
          m->m_pitch = r;
        }
        if (m->m_speed > 0x1000) {
          if (m->m_driveFlags & DRIVE_NO_LEAN) {
            m->m_lean >>= 1;
            if (m->m_lean == -1) {
              m->m_lean = 0;
            }
          } else {
            // the slope read alone and scaled in place (the original's lb and
            // sll in one register)
            int v = t->m_lists[m->m_racePos.m_sec1]
                        .m_lines[m->m_racePos.m_lane][m->m_racePos.m_pt1]
                        .m_lean;

            v *= 8;
            v = (m->m_lean * 2 + v) / 3;

            if (m->m_driftYaw) {
              int s = m->m_driftYaw << 12;
              int l = s >> 12;

              if (m->m_raceState == RaceSettings::DISCIPLINE_SUPERCROSS) {
                l = s >> 13;
              }
              // one test, the original's two slts into one register
              int past = v > 0 ? v < l : l < v;

              if (past) {
                v = l;
              }
            }
            m->m_lean = v;
          }
        }
      }
      if (m->m_hit) {
        Vector3 d, e, w, f, s;
        Vector3 *pe;
        long k;

        b.vx = m->m_lastTurnDir.vz;
        b.vy = 0;
        b.vz = -m->m_lastTurnDir.vx;
        k = b.Dot(m->m_velocity, 12);
        b.SetLength(12);
        d.SetMul(k, b);
        c.SetDiv(d, 0x1000);
        d.SetDiff(m->m_velocity, c);
        if (m->m_motorKind) {
          Decay(k, 0x5C2);
        } else {
          Decay(k, 0x199);
        }
        // &e in a register set before the call: the original's addiu in its
        // delay slot
        pe = &e;
        w.SetMul(k, b);
        pe->SetDiv(w, 0x1000);
        c.Set(e);
        if (abs(k) < 0x1000) {
          m->m_hit = 0;
        }
        e.SetSum(d, c);
        m->m_speed = e.Length();
        w = e;
        w.SetLength(12);
        s.SetMul(0x20, w);
        f.SetSum(s, m->m_dir);
        f.SetLength(12);
        Vector3 o = m->m_speed * f;
        s.SetDiv(o, 0x1000);
        e.Set(s);
        m->m_velocity.Set(e);
      } else if (m->m_onGround && !m->m_justLanded) {
        Vector3 *pb = &b;

        c.SetMul(m->m_dir, m->m_speed >> 2);
        pb->SetDiv(c, 0x400);
        m->m_velocity.Set(b);
      } else if (m->m_takeoff) {
        if (!(m->m_driveFlags & DRIVE_NO_TURN)) {
          Vector3 *pc = &c;

          b.SetDiff(m->m_pos, m->m_lastPos);
          b.Normalize();
          Vector3 d = b * (m->m_speed >> 2);
          pc->SetDiv(d, 0x400);
          m->m_takeoffVel.Set(c);
          m->m_velocity.vx = m->m_takeoffVel.vx;
          m->m_velocity.vz = m->m_takeoffVel.vz;
          if (m->m_raceState == RaceSettings::DISCIPLINE_SUPERCROSS) {
            m->m_takeoffVel.vy = m->m_takeoffVel.vy * 3 / 2;
          }
          m->m_touchedFloor = 0;
        } else {
          m->m_takeoffVel.vy = 0;
        }
      } else if (m->m_takeoffVel.vy) {
        if (m->m_raceState == RaceSettings::DISCIPLINE_MOTOCROSS) {
          m->m_takeoffVel >>= 2;
          m->m_touchedFloor = 0;
          m->m_velocity.vy += m->m_takeoffVel.vy;
        } else if (m->m_touchedFloor) {
          m->m_takeoffVel >>= 1;
          m->m_touchedFloor = 0;
          m->m_velocity.vy += m->m_takeoffVel.vy;
        } else {
          m->m_touchedFloor = 0;
        }
      }
      m->m_velocity.vy -= m->m_dt * 0xEB32 / 4096;
      m->m_lastTurnDir.Set(m->m_dir);
      m->m_rot.m[0][2] = m->m_dir.vx;
      m->m_rot.m[1][2] = m->m_dir.vy;
      m->m_rot.m[2][2] = m->m_dir.vz;
      b.vx = m->m_dir.vz;
      b.vy = 0;
      b.vz = -m->m_dir.vx;
      b.Normalize();
      m->m_rot.m[0][0] = b.vx;
      m->m_rot.m[1][0] = b.vy;
      m->m_rot.m[2][0] = b.vz;
      {
        Vector3 d;

        // half the step from m_dir to m_lastDir (unused), written out: e's
        // address then shares the hoisted sp + 0x50, and its block ends so r
        // takes its slot
        {
          Vector3 *pd = &d;

          Vector3 e = m->m_lastDir + m->m_dir;
          pd->SetDiv(e, 2);
        }
        c.SetCrossFix(m->m_dir, b);
        c.Normalize();
        m->m_rot.m[0][1] = c.vx;
        m->m_rot.m[1][1] = c.vy;
        m->m_rot.m[2][1] = c.vz;
        {
          Matrix r, out;
          int i;
          int sn, cs;

          r.t[2] = 0;
          r.t[1] = 0;
          r.t[0] = 0;
          {
            int a = -m->m_lean;

            if (a > 650) {
              a = 650;
            } else if (a < -650) {
              a = -650;
            }
          }
          i = (-m->m_lean * 3 / 4) & 0xFFF;
          cs = rcossin_tbl[i][1];
          sn = rcossin_tbl[i][0];
          SetRotZ(&r, sn, cs);
          out.Compose(&m->m_rot, &r);
          m->m_rot = out;
        }
      }
    }
    m = m->m_racePos.m_next->AiBike();
  } while (m->m_entry->Kind() == 2 && own != m->m_entry);
}

void MotoAi::ClearPoints() {
  int i;

  m_velNext = 0;
  m_velCount = 0;
  for (i = 0; i < 8; i++) {
    m_velHistory[i].vx = 0;
    m_velHistory[i].vy = 0;
    m_velHistory[i].vz = 0;
  }
}

void MotoAi::SetHitVelocity(Vector3 *v, int f) {

  m_velocity.Set(*v);
  Vector3 step = m_velocity * m_dt / 0x1000;
  m_pos.Copy(m_lastPos + step);
  m_hit = 1;
  if (f) {
    m_entry->m_crashAsk = -3;
  } else {
    m_hitFrames = 25;
  }
}

/* The model's motion state reset. The two identical branches around the store
 * of 25 (the permuter's) are merged by cross-jumping, but end the scheduler's
 * block there: without them GCC sets 25 and -1 in $v1 before the stores through
 * 0x318's address (19 off). 0x164's address is taken right after the -1, as the
 * original's. */
void MotoAi::ResetMotion() {
  Vector3 *v;

  m_groundLevel = 0x1000;
  m_groundEvent = GROUND_NONE;
  m_groundRate = 0;
  m_lastGroundRate = 0;
  m_speed = 0;
  m_velocity.Zero();
  m_unused30C.Zero();
  m_unused318.Zero();
  if (this) {
    m_hitFrames = 25;
  } else {
    m_hitFrames = 25;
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

void MotoAi::Bounce(Vector3 n, int k) {
  Vector3 h, d, r, t, u;
  int c, e, l;

  n.SetLength(12);
  h = m_velocity;
  d = m_velocity;
  d.SetLength(12);
  c = d.Dot(n, 12);
  e = h.Dot(n, 12);
  if (c < -4075) {
    Vector3 *pu = &u;
    Vector3 *pt = &t;

    pu->SetNeg(h);
    pt->SetDiv(*pu, 3);
  } else if (e > 0) {
    r.Set(h);
    goto add;
  } else {
    r.Set(n);
    r.MulFix(e);
    t.SetDiff(h, r);
  }
  r.Set(t);
add:
  t = n;
  r += t;
  l = r.Length();
  if (m_topSpeed < l) {
    l = m_topSpeed;
    r.SetLength(12);
    r.Set(r.MulFix(l));
  }
  m_speed = l;
  m_velocity.Copy(r);
  m_spinTime = 300;
  m_dir.Set(m_velocity);
  m_dir.SetLength(12);
  m_spin = 0;
  SetHitVelocity(&m_velocity, 0);
}

void MotoAi::Copy(MotoAi *s, CModuleMr3 *g) {
  RacePos *cs = &s->m_racePos;
  RacePos *cd = &m_racePos;
  int v;

  m_pos.Set(s->m_pos);
  m_angles = s->m_angles; // the angles and their pad
  cd->m_next = cs->m_next;
  cd->m_prev = cs->m_prev;
  cd->m_lastPrev = cs->m_lastPrev;
  cd->m_ahead = cs->m_ahead;
  cd->m_behind = cs->m_behind;
  cd->m_n1.Set(cs->m_n1);
  cd->m_n1Offset = cs->m_n1Offset;
  cd->m_s1 = cs->m_s1;
  cd->m_frac = cs->m_frac;
  cd->m_n2.Set(cs->m_n2);
  cd->m_n2Offset = cs->m_n2Offset;
  cd->m_s2 = cs->m_s2;
  cd->m_sec1 = cs->m_sec1;
  cd->m_pt1 = cs->m_pt1;
  cd->m_sec2 = cs->m_sec2;
  cd->m_pt2 = cs->m_pt2;
  cd->m_lastDist = cs->m_lastDist;
  cd->m_dist = cs->m_dist;
  cd->m_unused58 = cs->m_unused58;
  cd->m_lane = cs->m_lane;
  cd->m_place = cs->m_place;
  cd->m_groupRank = cs->m_groupRank;
  cd->m_placed = cs->m_placed;
  SetRotationXYZ(&m_angles, &m_pos);
  MotoBase::CopyColl(s);
  Reset(g);
  UpdateMatrix();
  m_matp->Copy(m_rot);
  v = s->m_moveSpeed;
  m_forwardSpeed = m_moveSpeed = m_speed = v;
  m_velocity.Set(s->m_baseVelocity);
  m_takeoffVel.Set(m_velocity);
  m_unused30C.Zero();
  m_unused318.Zero();
}

extern short gAcosTable[]; // angles by cosine

// r turned about y (the 0x1000 stored through r)
static inline void SetRotY(Matrix *r, int l) {
  int c = rcossin_tbl[l & 0xFFF][1];
  int s = rcossin_tbl[l & 0xFFF][0];

  r->t[2] = 0;
  r->t[1] = 0;
  r->t[0] = 0;
  r->m[1][1] = 0x1000;
  r->m[1][0] = 0;
  r->m[0][1] = 0;
  r->m[2][1] = 0;
  r->m[1][2] = 0;
  r->m[0][2] = s;
  r->m[2][2] = c;
  r->m[0][0] = c;
  r->m[2][0] = -s;
}

static inline void MulTransform(Matrix *r, Matrix *a, Matrix *out) {
  r->Mul(a, out);
  ((Vector3 *)&a->t)->RotateGte((Vector3 *)&out->t);
  *((Vector3 *)&out->t) += *((Vector3 *)&r->t);
}

/* Each bike of the run from this one: its lean from its turn, its drawn matrix
 * and position, its parts' angles, and whether it's slower than its section
 * allows. */
void MotoAi::Lean(MotoAi *m, Track *c) {
  RaceEntry *own = m->m_entry;

  do {
    if (m->m_onGround) {
      int a = m->m_lean;
      int v;

      if (a <= 0x80) {
        if (a < -0x80) {
          v = -1;
        } else {
          v = 0;
        }
      } else {
        v = 1;
      }
      m->m_steerDir = v;
    } else {
      m->m_steerDir = 0;
    }
    if (s_drifts) {
      Vector3 t;
      int a, d;

      m->m_matp = &m->m_driftRot;
      t.vx = m->m_avoidVel.vx + m->m_velocity.vx;
      t.vy = 0;
      t.vz = m->m_avoidVel.vz + m->m_velocity.vz;
      t.Normalize();
      a = gAcosTable[(t.vz + 0x1000) >> 1];
      if (t.vx < 0) {
        a = -a;
      }
      d = a - m->m_yaw;
      m->m_yaw = a;
      if (!m->m_far) {
        int l = m->m_driftYaw;
        int k = 0;

        if (!(m->m_driveFlags & DRIVE_NO_LEAN)) {
          if (d < -0x18) {
            k = -0x2AA;
          } else if (d > 0x18) {
            k = 0x2AA;
          }
          l = (l * 7 + k) / 8;
        } else {
          l = (l << 10) >> 12;
        }
        if (m->m_raceState != RaceSettings::DISCIPLINE_SUPERCROSS && l) {
          Matrix r, out;

          SetRotY(&r, l);
          MulTransform(&r, &m->m_rot, &out);
          m->m_driftRot = out;
        } else {
          m->m_driftRot = m->m_rot;
        }
        m->m_driftYaw = l;
        if (m->m_driveFlags & DRIVE_NO_LEAN) {
          m->m_yawOffset = 0;
        } else {
          m->m_yawOffset = l;
        }
        goto done;
      }
    }
    *m->m_matp = m->m_rot;
  done:
    m->KeepLast();
    m->m_baseVelocity.Set(m->m_velocity);
    {
      int v = m->m_speed;

      m->m_stepped = 1;
      m->m_moveSpeed = v;
      m->m_forwardSpeed = v;
    }
    m->RevsFromSpeed();
    m->UpdateVelocity();
    m->m_angles.vx = -m->m_dir.vy >> 2;
    m->m_angles.vy = m->m_yaw;
    m->m_angles.vz = m->m_lean;
    if (m->m_onGround) {
      m->m_pos.vy = m->m_floorY;
    }
    {
      Vector3 p = m->m_pos;

      if (!m->m_far) {
        p.vy -= m->m_pitchDrop;
      }
      m->m_matp->SetTrans(p);
      if (m->m_landFrames) {
        Matrix r = m->m_rot;
        Vector3 q = p;
        Vector3 o, s;

        r.t[2] = 0;
        r.t[1] = 0;
        r.t[0] = 0;
        // Workaround: the original's dead `slti $v0, $v0, 0x9` after the subu
        // is a test whose two arms jump2 cross-jumped; the same multiply in
        // both arms gives it.
        {
          int n = m->m_landFrames;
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
        m->m_matp->SetTrans(q);
      }
      {
        SVECTOR a;

        a.vx = (m->m_frontWheelAngle << 12) / 0x6488;
        a.vy = 0;
        a.vz = 0;
        m->m_entry->m_anim.m_chans[24].m_angles = a;
      }
      {
        SVECTOR a;

        a.vx = (m->m_frontWheelAngle << 12) / 0x6488;
        a.vy = 0;
        a.vz = 0;
        m->m_entry->m_anim.m_chans[23].m_angles = a;
      }
      {
        Vector3 a;

        a.Set(0, 0, m->m_pitchMove);
        m->m_entry->m_anim.m_chans[22].m_offset.Set(a);
      }
      {
        SVECTOR a;
        int x = m->m_pitchTurn;

        a.vx = x;
        a.vy = 0;
        a.vz = 0;
        m->m_entry->m_anim.m_chans[21].m_angles = a;
      }
    }
    m->m_braking = 0;
    {
      // m_lineBase is copied into b before the first test (then its load and
      // m_lineScale's come first, as the original's), and r0 holds it and then
      // the first speed. Each line's point is taken as a pointer, then its
      // height: the original's addu operand order (row first) and the
      // registers after it.
      int k;
      int r0, b, v, v2;

      r0 = m->m_lineBase;
      k = m->m_lineScale;
      {
        TrackLine *l = &c->m_lists[m->m_racePos.m_sec1]
                            .m_lines[m->m_racePos.m_lane][m->m_racePos.m_pt1];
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
      if (m->m_raceState == RaceSettings::DISCIPLINE_DRAGSTER) {
        r0 <<= 1;
      }
      {
        TrackLine *l = &c->m_lists[m->m_racePos.m_sec2]
                            .m_lines[m->m_racePos.m_lane][m->m_racePos.m_pt2];
        v2 = l->m_height << 11;
        if (b < v2) {
          v2 = (k * ((v2 - b) >> 2) >> 10) + b;
        }
        if (m->m_raceState == RaceSettings::DISCIPLINE_DRAGSTER) {
          v2 <<= 1;
        }
        if (v2 < r0 && m->m_speed >= r0 - 0x14000) {
          m->m_braking = 1;
        }
      }
    }
    m->m_throttleHeld = m->m_braking == 0;
    m = (MotoAi *)m->m_racePos.m_next->m_bike;
  } while (m->m_entry->Kind() == 2 && own != m->m_entry);
}

// Its acceleration at its speed (m_accelNow): from its setting (the start's,
// the slow one or m_accel0) at a stop down to a third of it at its top speed
void MotoAi::Accel(int max) {
  int top;

  if (m_starting) {
    int d = m_racePos.m_dist - m_racePos.m_lastDist;

    if (d >= 0 && d < m_startDist) {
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

void MotoAi::Behave(MotoAi *m, RaceEntry *b, CModuleMr3 *o, RaceSettings *h,
                    Track *c) {
  RaceEntry *own = m->m_entry;
  MotoAi *lead = ((MotoAi *)c->m_ringFirst->m_bike);

  do {
    if (m->m_racePos.m_place != -1) {
      if (c->m_finalStretch) {
        m->m_behaviour = BEHAVIOUR_FINISHED;
        m->m_target = 0;
      } else if (m->m_behaviour == BEHAVIOUR_START) {
        int d = m->m_racePos.m_dist - m->m_racePos.m_lastDist;

        if (d < 0) {
          d += c->m_lapLength;
        }
        if (d >= m->m_startDist) {
          m->m_behaviour = BEHAVIOUR_LINE;
        }
      } else {
        RaceEntry *nb = m->m_racePos.m_next;

        if (m->m_behaviour == BEHAVIOUR_HELD) {
          if (c->Gap(&m->m_racePos, &m->m_target->m_racePos) < 0) {
            m->m_behaviour = BEHAVIOUR_LINE;
            m->m_target = 0;
          } else if (!m->AtStop(c)) {
            m->m_behaviour = BEHAVIOUR_FOLLOW_CLOSE;
          }
        } else if (nb->Kind() == 2 &&
                   (m->m_raceState == RaceSettings::DISCIPLINE_SPEED ||
                    m->m_raceState == RaceSettings::DISCIPLINE_DRAGSTER ||
                    m->m_raceState == RaceSettings::DISCIPLINE_TRAFFIC)) {
          MotoAi *n = (MotoAi *)nb->m_bike;

          if (n->m_group < m->m_group) {
            int d = c->Gap(&m->m_racePos, &n->m_racePos);

            if (d < s_closeFollowGap && d > 0) {
              m->m_behaviour = BEHAVIOUR_FOLLOW_CLOSE;
              m->m_target = n;
            }
          }
        }
        if (m->m_behaviour == BEHAVIOUR_FOLLOW_CLOSE && m->AtStop(c) &&
            c->Gap(&m->m_racePos, &m->m_target->m_racePos) < s_closeFollowGap) {
          m->m_behaviour = BEHAVIOUR_HELD;
        }
        if (m->m_behaviour != BEHAVIOUR_HELD &&
            m->m_behaviour != BEHAVIOUR_START &&
            m->m_behaviour != BEHAVIOUR_FOLLOW_CLOSE &&
            m->m_behaviour != BEHAVIOUR_TRAFFIC_STOP) {
          m->m_behaviour = BEHAVIOUR_LINE;
          m->m_target = 0;
          if (m->m_racePos.m_place < c->m_playerPlace ||
              c->m_playerPlace == -1) {
            if ((c->m_groupBehind + 1 == m->m_group ||
                 (c->m_groupBehind == 0 && m->m_group == 0)) &&
                m->m_racePos.m_groupRank == c->m_groupSize[m->m_group] - 1 &&
                s_breakGap < c->Gap(&lead->m_racePos,
                                    &c->m_groups[m->m_group][0]->m_racePos)) {
              if (m->m_breakTime > 0) {
                m->m_behaviour = BEHAVIOUR_BREAK_AWAY;
                m->m_target = lead;
                m->m_breakTime -= gTimer.m_frameMs;
              }
            }
          } else if (m->m_racePos.m_place == c->m_playerPlace + 1) {
            m->m_behaviour = BEHAVIOUR_FOLLOW;
            m->m_target = lead;
          }
        }
        if (m->m_behaviour == BEHAVIOUR_LINE &&
            m->m_racePos.m_groupRank + 1 < c->m_groupSize[m->m_group]) {
          m->m_behaviour = BEHAVIOUR_FOLLOW;
          m->m_target =
              (((MotoAi *)c->m_groups[m->m_group][m->m_racePos.m_groupRank + 1])
                   ->m_entry)
                  ->AiBike();
        }
        {
          int k = c->m_rivalGroup;

          if (k == m->m_group) {
            int i = m->m_racePos.m_groupRank;
            int j = i + 1;

            if (i == 0 && j < c->m_groupSize[k]) {
              m->m_behaviour = BEHAVIOUR_FOLLOW_CLOSE;
              m->m_target = ((MotoAi *)c->m_groups[k][j])->m_entry->AiBike();
            }
          }
        }
      }
    }
    m->m_driveFlags = 0;
    switch (m->m_behaviour) {
    case BEHAVIOUR_TRAFFIC_STOP:
      m->m_behaviour = BEHAVIOUR_LINE;
      m->m_driveFlags |= DRIVE_STOP;
      break;
    case BEHAVIOUR_START:
      m->m_driveFlags |= DRIVE_NO_TURN;
      break;
    case BEHAVIOUR_PRESS:
      m->m_driveFlags |= DRIVE_PLAYER_PACE;
      break;
    case BEHAVIOUR_FINISHED:
      m->m_driveFlags |= DRIVE_SLOW;
      break;
    case BEHAVIOUR_BREAK_AWAY:
      m->m_driveFlags |= DRIVE_HALF_LINE;
      break;
    case BEHAVIOUR_FOLLOW: {
      int d = c->Gap(&m->m_racePos, &m->m_target->m_racePos);

      if (s_followSlowGap < d) {
        m->m_driveFlags |= DRIVE_SLOW;
      } else if (m->m_target->m_entry->Kind() == 1) {
        m->m_driveFlags = DRIVE_SLOW;
      } else if (s_followCapGap < d) {
        m->m_driveFlags |= DRIVE_CAP_TARGET;
      } else {
        m->m_driveFlags |= DRIVE_HALF_LINE;
      }
      break;
    }
    case BEHAVIOUR_FOLLOW_CLOSE: {
      int d = c->Gap(&m->m_racePos, &m->m_target->m_racePos);

      if (d <= s_closeFollowGap) {
        if (s_closeStopGap < d) {
          m->m_driveFlags |= (DRIVE_CAP_TARGET | DRIVE_CLOSE);
        } else {
          m->m_driveFlags |= (DRIVE_STOP | DRIVE_CLOSE);
        }
        break;
      }
    }
    case BEHAVIOUR_HELD:
      m->m_driveFlags |= (DRIVE_SLOW | DRIVE_CLOSE);
      break;
    }
    s_pressureMax = 0;
    m->m_pressure = 0;
    if (c->m_playerPlace != -1) {
      int k = m->m_racePos.m_place - c->m_playerPlace;

      if (m->m_racePos.m_place < c->m_playerPlace) {
        k = c->m_playerPlace - m->m_racePos.m_place;
      }
      if (k == 1) {
        int d = c->Gap(&lead->m_racePos, &m->m_racePos);

        if (s_pressMin < d && d < s_pressMax && m->m_pressTime > 0) {
          int lim;

          m->m_pressTime -= gTimer.m_frameMs;
          if (d > 0) {
            lim = s_pressMax;
          } else {
            lim = s_pressMin;
          }
          m->m_pressure = (lim - d) / (lim >> 12);
        }
        if (m->m_pressure > s_pressureMax) {
          s_pressureMax = m->m_pressure;
        }
      }
    }
    if (s_pressureMax) {
      m->m_behaviour = BEHAVIOUR_PRESS;
      m->m_target = lead;
      m->m_driveFlags |= DRIVE_PLAYER_PACE;
    }
    m->m_surface = 0;
    if (m->m_bodyColl->m_face) {
      m->m_surface = m->m_bodyColl->m_face->m_surface;
    }
    if (h->m_discipline == RaceSettings::DISCIPLINE_SPEED) {
      u32 k = m->m_surface;

      if (k && k != 4 && k != 6 && k != 7) {
        m->m_driveFlags |= (DRIVE_HALF_LINE | DRIVE_SLOWED);
      }
    } else if (h->m_discipline == RaceSettings::DISCIPLINE_MOTOCROSS) {
      u32 k = m->m_surface;

      if (k && k != 6 && k != 7) {
        m->m_driveFlags |= DRIVE_HALF_LINE;
      }
    } else if (h->m_discipline == RaceSettings::DISCIPLINE_SUPERCROSS) {
      u32 k = m->m_surface;

      if (k >= 2 && k != 6 && k != 7 && k != 4) {
        m->m_driveFlags |= DRIVE_HALF_LINE;
      } else if (k == 4) {
        m->m_driveFlags |= (DRIVE_NO_JUMP | DRIVE_NO_LEAN);
      }
    }
    m = (MotoAi *)m->m_racePos.m_next->m_bike;
  } while (m->m_entry->Kind() == 2 && own != m->m_entry);
}

// The first test inverted (its done = 1 placed last, as the original's), done =
// 1 before k = 0 (not cross-jumped with it), the bit tests as == 0 (not xori;
// bit 0 tested as the while's entry, not in the if), and own on the left of the
// loop's test.
void MotoAi::PickLane(MotoAi *m, Track *c) {
  RaceEntry *own = m->m_entry;

  do {
    int d;

    d = m->m_playerGap =
        c->Gap(&m->m_racePos, &((MotoAi *)c->m_ringFirst->m_bike)->m_racePos);
    m->m_far = (s_nearMax < d) | (d < s_nearMin);
    m->m_dt = (gTimer.m_frameMs << 12) / 1000;
    m->m_frameMs = gTimer.m_frameMs;
    if (!m->m_far) {
      int k = m->m_racePos.m_lane;
      MotoAi *n = (MotoAi *)m->m_racePos.m_next->m_bike;
      int done = 0;

      if ((u32)(m->m_raceState - RaceSettings::DISCIPLINE_MOTOCROSS) >= 2) {
        if (m->m_behaviour == BEHAVIOUR_FOLLOW ||
            m->m_behaviour == BEHAVIOUR_FOLLOW_CLOSE) {
          if (m->m_target == n) {
            k = n->m_racePos.m_lane;
            done = 1;
          }
        } else if (m->m_behaviour == BEHAVIOUR_LINE ||
                   m->m_behaviour == BEHAVIOUR_BREAK_AWAY) {
          TrackLine **rows = c->m_lists[m->m_racePos.m_sec1].m_lines;

          if (abs((rows[k][m->m_racePos.m_pt1].m_offset -
                   rows[0][m->m_racePos.m_pt1].m_offset)
                  << 9) < 0x1000) {
            done = 1;
            k = 0;
          }
        }
      } else {
        done = 1;
      }
      if (!done) {
        int j = n->m_racePos.m_lane;
        // Workarounds for the next model's mask: the row's index pinned to $v1,
        // and the lane kept live past its scaling, so local alloc doesn't tie
        // the two (the original's lane in $a2, the table and the scaled lane in
        // $a0).
        register int p asm("$3") = n->m_racePos.m_pt1;
        int bits = c->m_lists[n->m_racePos.m_sec1].m_lines[j][p].m_flags;
        KEEP_LIVE(j);
        bits &= 0x3F;

        if (((bits >> k) & 1) == 0 && bits) {
          k = 0;
          while (((bits >> k) & 1) == 0) {
            k++;
          }
        }
      }
    }
    m = (MotoAi *)m->m_racePos.m_next->m_bike;
  } while ((int)(m->m_entry->m_flags << 26) >> 27 == 2 && own != m->m_entry);
}

// VecAddTo as a void function (D88): declared returning its pointer, the call
// sets $v0, which keeps x, w's first copy's pointer out of $v0 in local alloc
// (the original's $v0)

// Matched in group D88 from D80c's 52 aligned; the shapes each pass found are
// in docs/matching (issue-44-langimg-chunk43.md, groups D14 to D88).

// A product and its translation's rotation, as an inline: the matrices'
// addresses passed in are substituted at each use, so each call gets them fresh
// (the original's), not one pseudo per address that CSE merges and loop.c
// hoists
static inline void MulRotateTrans(Matrix *r, Matrix *a, Matrix *out) {
  r->Mul(a, out);
  ((Vector3 *)&a->t)->RotateGte((Vector3 *)&out->t);
}
// w turned by f and moved by ft (D80b): x passed bare, so both calls get &x
// fresh, as the original's, while the caller's px for the next two calls is
// hoisted (the original's 0xFC)
static inline void TransformBy(Matrix *f, Vector3 *w, Vector3 *x, Vector3 *ft) {
  f->Rotate(w, x);
  *x += *ft;
}
// qt plus r's translation, r's taken inside: the original's fresh r.t (D80b)
static inline void AddTrans(Vector3 *qt, Matrix *r) {
  *qt += *((Vector3 *)r->t);
}
// A rotation through a one-call inline (D80b, D80c): its matrix's address is
// substituted, so each call gets it fresh, as the original's, and loop.c hoists
// only the original's six addresses
static inline void RotationFrom(Matrix *r, SVECTOR *e) { r->Rotation(e); }

/* Each bike of the run from this one: the floor under it and its wheels, its
 * state on the ground, its height from the race's height map, a hit wall's
 * push, and its wheels' points from its turned matrix. */
void MotoAi::Ground(MotoAi *m, CollSurface *g, CModuleMr3 *o) {
  RaceEntry *own = m->m_entry;

  do {
    Vector3 v;
    // The floor's and the first wheel's cell copy, one variable for both
    // (D80c): the copy is then kept apart from the cell in both blocks, as the
    // original's (c in $s2)
    CollFace *c;

    {
      CollFace *cell = 0;
      int k;

      v = m->m_pos;
      k = g->FindFace(&v, m->m_bodyColl->m_face, 0);
      if (k != -1) {
        cell = &g->m_faces[k];
      }
      c = cell;
      if (!c) {
        Vector3 *n = &m->m_floorUp;

        m->m_floorY = 0;
        m->m_floorUp.vx = 0;
        n->vy = 0x1000;
        n->vz = 0;
      } else {
        CollPos *st;
        int y = c->Height(&v, &m->m_floorUp);

        v.vy = y;
        m->m_floorY = y;
        st = m->m_bodyColl;
        st->m_lastFace = st->m_face;
        st->m_face = (CollFace *)c;
        st->m_pos.Set(v);
        m->m_floorUp >>= 14;
      }
    }
    if (m->m_raceState == RaceSettings::DISCIPLINE_SPEED ||
        m->m_raceState == RaceSettings::DISCIPLINE_DRAGSTER ||
        m->m_raceState == RaceSettings::DISCIPLINE_TRAFFIC) {
      m->m_onGround = MotoBase::GROUND_BOTH;
    } else if (!m->m_jump) {
      int was = m->m_onGround;

      // vy on the left: the original loads it first
      if (!(m->m_pos.vy > m->m_floorY) ||
          ((m->m_driveFlags & DRIVE_NO_JUMP) && was)) {
        m->m_onGround = MotoBase::GROUND_BOTH;
      } else {
        m->m_onGround = 0;
      }
      m->m_takeoff = 0;
      m->m_justLanded = 0;
      if (was) {
        if (!m->m_onGround) {
          m->m_takeoff = 1;
        }
      } else if (m->m_onGround) {
        m->m_justLanded = 1;
        m->m_landFrames = 16;
        m->m_landDir.Set(m->m_dir);
        m->m_touchedFloor = 0;
        m->m_takeoffVel.vy = 0;
        m->m_groundEvent = GROUND_LANDED;
      }
    } else if (!(m->m_floorY < m->m_pos.vy)) {
      m->m_pos.vy = m->m_floorY;
      m->m_touchedFloor = 1;
    }
    if (m->m_jump == JUMP_ENDED) {
      m->m_jump = JUMP_NONE;
    }
    if (m->m_onGround) {
      TrackBumps *h;
      u8 *p;
      int d;
      int kind;

      if (m->m_unused36C) {
        m->m_unused36C = 0;
      }
      // The cell's kind read into a variable first (D80c): the original's lb,
      // before the height map's pointer
      kind = m->m_bodyColl->m_face->m_surface;
      h = o->m_bumps;
      p = h->m_maps[h->m_bySurface[kind & 7] & 7];
      // pos set before the branch (D88): CSE folds vx's read into 0x64($s1),
      // but vz's stays through pos (in another block, combine can't fold it),
      // the original's $s2, set in the bnez's slot
      Vector3 *pos = &m->m_pos;
      if (!p) {
        d = 0;
      } else {
        // x first, then z + x: the sum takes z's register, as the original's
        // (D88)
        int x = (pos->vx >> 9) & 0x3F;
        int z = (pos->vz >> 3) & 0xFC0;

        d = (p[z + x] - 0x80) << 2;
      }
      m->m_pos.vy += d;
    }
    if (m->m_bodyColl) {
      Vector3 n, p;
      int k;

      p.Set(m->m_pos);
      k = m->m_bodyColl->Move(&p);
      if (k >= 0) {
        VecFromAngle(&m->m_bodyColl->m_face->m_edgeParts[k], &n, 0x1A);
      }
      if (k != -1) {
        m->Bounce(n, 0x666);
        m->m_jump = JUMP_NONE;
      }
    }
    {
      Matrix f;
      // The first wheel's cell, set at the turn's end (D80c, D88): live across
      // x, w's block, it ranks under the copy and the wheel's other pseudos and
      // takes the original's $s3, which moves w, v, g, the 1 and 0x1000 to the
      // original's $s4-$fp
      CollFace *cell;
      {
        int a = m->m_groundEvent;
        int prev = m->m_groundLevel;

        if (a) {
          if (a == 1) {
            m->m_groundLevel = 0x1000;
          } else if (a == 2) {
            m->m_groundLevel = 0;
          }
        }
        m->m_lastGroundRate = m->m_groundRate;
        m->m_groundRate = ((m->m_groundLevel - prev) << 12) / m->m_dt;
      }
      {
        // The model's matrix from its three angles (0x29C about y, then 0x298
        // about x, 0x2A0 about z), written in place: its locals then take the
        // original's slots from 0x58
        {
          Matrix q, r;
          SVECTOR e1;
          Matrix t;
          SVECTOR e2;
          Matrix s;
          SVECTOR e3;

          // Each angle read before its vector's stores (D88): sched1 then has
          // it, and the rotation's &r, ahead of the m_groundEvent block's and
          // the zeros' stores (the original's)
          {
            int y = m->m_yaw;

            e1.vx = 0;
            e1.vy = y;
            e1.vz = 0;
          }
          RotationFrom(&r, &e1);
          // t[2] stored first, as the original's (D88)
          r.t[0] = r.t[1] = r.t[2] = 0;
          {
            int x = m->m_pitch;

            e2.vx = x;
          }
          e2.vy = 0;
          e2.vz = 0;
          RotationFrom(&t, &e2);
          t.t[0] = t.t[1] = t.t[2] = 0;
          MulRotateTrans(&r, &t, &q);
          AddTrans(q.Trans(), &r);
          {
            int z = m->m_lean;

            e3.vx = 0;
            e3.vy = 0;
            e3.vz = -z;
          }
          RotationFrom(&s, &e3);
          s.t[0] = s.t[1] = s.t[2] = 0;
          MulRotateTrans(&q, &s, &f);
          // f.t through the accessor at both of its VecAdds, no variable
          // (D80c): loop.c hoists and matches the two (the original's 0x3C
          // spilled at 0xF8, its pseudo made after q.t's, so its slot is after
          // q.t's 0xF4), and the Vector3::RotateGte's f.t before them stays
          // fresh. The first wheel's cell = 0 here, in VecAdd's delay slot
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
          pw->vz = 0xCF5;
          TransformBy(&f, &w, &x, f.Trans());
          px = &x;
          w.SetDiff(m->m_pos, *px);
          // Both copies load x, y, z before their stores (D88), the original's
          m->m_rearPt.Set(w);
          w.SetSum(m->m_pos, *px);
          m->m_frontPt.Set(w);
          // The wheels' floors in x, w's block, the second wheel's nested in
          // the first's, n before v: their locals then take the original's
          // slots (0x78-0xB4)
          {
            Vector3 n, v;
            int k;

            v = m->m_rearPt;
            k = g->FindFace(&v, m->m_frontColl->m_face, 0);
            if (k != -1) {
              cell = &g->m_faces[k];
            }
            c = cell;
            // The copy kept (D88): CSE would replace c with cell, and the
            // original keeps both ($s3, $s2)
            OPAQUE(c);
            if (!c) {
              // n.vy through a pointer: the original's hoisted &n
              Vector3 *pn = &n;

              n.vx = 0;
              pn->vy = 0x1000;
              n.vz = 0;
              m->m_rearFloorY = 0;
            } else {
              CollPos *st;
              int y = c->Height(&v, &n);

              v.vy = y;
              m->m_rearFloorY = y;
              st = m->m_frontColl;
              st->m_lastFace = st->m_face;
              st->m_face = (CollFace *)c;
              st->m_pos.Set(v);
            }

            {
              CollFace *cell = 0;
              CollFace *c;
              Vector3 n, v;
              int k;

              v = m->m_frontPt;
              k = g->FindFace(&v, m->m_rearColl->m_face, 0);
              if (k != -1) {
                cell = &g->m_faces[k];
              }
              c = cell;
              if (!c) {
                Vector3 *pn = &n;

                n.vx = 0;
                pn->vy = 0x1000;
                n.vz = 0;
                m->m_frontFloorY = 0;
              } else {
                CollPos *st;
                int y = c->Height(&v, &n);

                v.vy = y;
                m->m_frontFloorY = y;
                st = m->m_rearColl;
                st->m_lastFace = st->m_face;
                st->m_face = (CollFace *)c;
                st->m_pos.Set(v);
              }
            }
          }
        }
      }
    }
    m = (MotoAi *)m->m_racePos.m_next->m_bike;
  } while (m->m_entry->Kind() == 2 && own != m->m_entry);
}

int MotoAi::AtStop(Track *t) {
  return t->m_lists[m_racePos.m_sec1]
             .m_lines[m_racePos.m_lane][m_racePos.m_pt1]
             .m_flags != 0;
}

/* Was chunk_44's head (docs/matching/issue-45-langimg-chunk44.md). */

// The getter's call through WithBarAngle sets its argument before the sum and
// the halving, as the original; called directly, the move comes out last before
// the jal.
static inline int WithBarAngle(MotoAi *b, int v, int *w) {
  *w = b->GetBarAngle();
  return v;
}

/* The lean pass over the ring of the AI's bikes from b: each one's wheels
 * turned by its speed (m_frontWheelRate, m_frontWheelAngle by m_dt), its
 * model's channel's z angle from m_barAngle (a quarter of the turn eased in,
 * MotoBase::GetSteerAngle to MotoBase::SetBarAngle), and its three lean targets
 * eased in a quarter of the way (set at once when m_justLanded is). */
void MotoAi::Wheels(MotoAi *b) {
  RaceEntry *first = b->m_entry;

  do {
    if (!b->m_far) {
      int r = (b->m_speed << 12) / 1638;
      int s5, s4, s3;

      b->m_frontWheelRate = r;
      b->m_frontWheelAngle += r * b->m_dt / 4096;
      if (b->m_onGround) {
        int d = b->m_dir.vy - b->m_lastDir.vy;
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
        st = b->m_raceState;
        if (st != RaceSettings::DISCIPLINE_SPEED &&
            st != RaceSettings::DISCIPLINE_DRAGSTER &&
            st != RaceSettings::DISCIPLINE_TRAFFIC) {
          // A workaround: the turn pinned to the original's $a0, its product
          // built in a pseudo (pinned, it is built in $a0 throughout).
          register int a asm("$4");
          int p;
          int v;
          int w;
          SVECTOR t;
          SVECTOR *pt;

          if (st == 2) {
            p = b->m_lean * 80;
          } else {
            p = b->m_lean * 40;
          }
          a = p;
          if (b->m_targetSpeed - b->m_speed < 0) {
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
            register int c asm("$3") = n < -0x1000  ? -0x1000
                                       : n > 0x1000 ? 0x1000
                                                    : n;
            v = c;
          }
          if (st == 2) {
            int f = 0x1000 - b->m_speed / 30;

            if (f < 0) {
              f = 0;
            }
            v = v * f / 4096;
          }
          v = WithBarAngle(b, (b->GetSteerAngle() + v * 0xB33 / 4096) / 2, &w);
          b->SetBarAngle((v + w) / 2);
          b->SetSteerAngle(v);
          {
            // The clamped bar angle, then its z angle in the same variable (the
            // original's $v1 for both)
            int c = w < -0xB33 ? -0xB33 : w > 0xB33 ? 0xB33 : w;
            pt = &t;
            t.vx = 0;
            pt->vy = 0;
            {
              int q = c << 12;
              c = q / 25736;
              pt->vz = c;
            }
          }
          b->m_entry->m_anim.m_chans[1].m_angles = t;
        }
      } else {
        s5 = 40;
        s4 = -227;
        s3 = -1000;
      }
      if (b->m_justLanded) {
        b->m_pitchMove = s5;
        b->m_pitchTurn = s4;
        b->m_pitchDrop = s3;
      } else {
        b->m_pitchMove = (b->m_pitchMove * 3 + s5) / 4;
        b->m_pitchTurn = (b->m_pitchTurn * 3 + s4) / 4;
        b->m_pitchDrop = (b->m_pitchDrop * 3 + s3) / 4;
      }
    }
    b = ((MotoAi *)b->m_racePos.m_next->m_bike);
  } while (((b->m_entry->m_flags << 26) >> 27) == 2 && first != b->m_entry);
}

/* The file's data (0x800C7684): the class's vtable. */
// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
