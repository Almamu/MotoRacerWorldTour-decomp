#include "langimg/traffic.h"
#include "common.h"
#include "langimg/mesh.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/plane.h"
#include "langimg/race.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "match.h"
#include <memory.h>
#include <stdlib.h>

/* The game's code built with GCC 2.91.66, -G8, split addresses: the track's
 * walks to a place and the Traffic mode's cars (traffic.h). One original file
 * (docs/source_files.md): the old chunk_48 and chunk_49, which reads chunk_48's
 * tables; its data is those tables, its .sbss two normals.
 * (docs/matching/issue-49-langimg-chunk48.md,
 * docs/matching/issue-50-langimg-chunk49.md) */

// A vector with its padding, 16 bytes (an SDK VECTOR's stack slot)
struct Vec4Padded : Vector3 {
  long pad;
};

TrackSection *TrackSections::SectionAt(int i) {
  TrackSection *sections = m_sections;
  TrackSection *section = 0;

  if (sections && i != -1) {
    section = &sections[i];
  }
  return section;
}

/* A walk of step points from point *pt of section *sec, through
 * TrackSection::Walk, into the next or previous sections when it runs off one
 * end (TrackSections::WalkToNext); *sec and *pt updated. 0 (and *dist the
 * largest) when it ends nowhere. */
int TrackSections::WalkTo(short *sec, short *pt, Vector3 *pos, int *dist,
                          s8 step, int bounds, int f, TrackPathPoint *end) {
  int found = 0;
  int lowBound = -1;
  int highBound = -1;

  if (bounds != -1) {
    lowBound = bounds & 0xFFFF;
    highBound = (u32)bounds >> 16;
  }
  if (*pt != -1) {
    TrackSection *section = SectionAt(*sec);
    int point = *pt;

    if (section) {
      point =
          section->Walk(point, pos, dist, step, f, end, highBound, lowBound);

      if (point != -1) {
        if (point == 0) {
          if (step <= 0) {
            *pt = 0;
            if (WalkToNext(sec, pt, pos, dist, 0, bounds)) {
              found = 1;
            } else {
              found = *dist > 0;
            }
          } else {
            *pt = 0;
            found = 1;
          }
        } else if (point == section->m_pointCount - 1 && step >= 0) {
          *pt = point;
          if (WalkToNext(sec, pt, pos, dist, 1, bounds)) {
            found = 1;
          } else {
            short *nextId = &section->m_ahead.m_section->m_id;
            short nextSec, nextPt;

            nextPt = 0;
            nextSec = *nextId;
            if (nextId) {
              if (WalkToNext(&nextSec, &nextPt, pos, dist, 0, bounds) &&
                  *dist >= 0) {
                *pt = nextPt;
                *sec = nextSec;
                found = 1;
              }
            } else {
              found = *dist >= 0;
            }
          }
        } else {
          *pt = point;
          found = 1;
        }
      }
    }
  }
  if (!found) {
    *dist = 0x7FFFFFFF;
  }
  return found;
}

// WalkToNext's candidates, the links it follows
#define LANE_CANDIDATES_MAX 16

// A candidate point: its section, its distance and the point
struct LaneCandidate {
  int sec;
  int dist;
  int pt;

  // The 16 candidates emptied
  static inline void ClearAll(LaneCandidate *candidates);
};

inline void LaneCandidate::ClearAll(LaneCandidate *candidates) {
  int j;

  for (j = 0; j < LANE_CANDIDATES_MAX; j++) {
    candidates[j].sec = -1;
    candidates[j].dist = 0x7FFFFFFF;
    candidates[j].pt = -1;
  }
}

// found and onSegment are declared after the first call: both cross the later
// calls, so sched1 may move their sets above this one, and as the last insns
// expanded they come out after the copy into $fp, which sched2's tie keeps
// (found's 1 after the addu, as the original's). Declared first, they stay at
// the block's top (group D28c). The original's two loads before the init loop
// that nothing reads (bounds into $t2, -1 into $v1) are kept by the KEEP_LIVEs
// below, the -1
// pinned to $v1 (unpinned it takes $t1); no plainer source found gives them
// (group D28b).
int TrackSections::WalkToNext(short *sec, short *pt, Vector3 *pos, int *dist,
                              int dir, int bounds) {
  LaneCandidate candidates[LANE_CANDIDATES_MAX];
  short nextSec, nextPt;
  TrackSection *section = SectionAt(*sec);
  int found = 1;
  int onSegment = 0;
  TrackSection::TrackSectionLink *link;
  int i, best, nearest;
  int count;
  TrackPathPoint *end;
  int step; // an int, narrowed at the call (the original's sll/sra of the -1 or
            // 1)

  // Workaround: the original's dead loads of bounds and -1 before the init loop
  KEEP_LIVE(bounds);
  {
    register int minusOne asm("$3") = -1;
    KEEP_LIVE(minusOne);
  }
  LaneCandidate::ClearAll(candidates);
  switch (dir) {
  case 0: // behind
    link = &section->m_behind;
    break;
  case 1: // ahead
    link = &section->m_ahead;
    break;
  }
  count = 0;
  for (; link; link = link->m_next) {
    if (link->m_section) {
      TrackSection *next;

      nextSec = link->m_section->m_id;
      next = SectionAt(nextSec);
      switch (dir) {
      case 0:
        end = section->First();
        step = -1;
        nextPt = next->m_pointCount - 1;
        break;
      case 1:
        end = section->Last();
        nextPt = 0;
        step = 1;
        break;
      }
      if (WalkTo(&nextSec, &nextPt, pos, &candidates[count].dist, step, bounds,
                 1, end)) {
        candidates[count].sec = nextSec;
        candidates[count].pt = nextPt;
        onSegment = SectionAt(nextSec)->m_segment != -1;
      }
      count++;
    }
  }
  best = -1;
  nearest = 0x7FFFFFFF;
  for (i = 0; i < LANE_CANDIDATES_MAX; i++) {
    if (candidates[i].dist >= 0 && candidates[i].sec != -1 &&
        candidates[i].dist < nearest) {
      if (!onSegment || SectionAt(candidates[i].sec)->m_segment != -1) {
        nearest = candidates[i].dist;
        best = i;
      }
    }
  }
  if (best != -1) {
    *sec = candidates[best].sec;
    *pt = candidates[best].pt;
    *dist = candidates[best].dist;
  } else {
    found = 0;
  }
  return found;
}

int TrackSections::FindPointBehind(int deep, TrackSection **pSection,
                                   int *pPoint, Vector3 *pos, int *pAhead,
                                   int *pPastEnd) {
  int found = 0;
  int lastAhead = 0;
  TrackSection *section = *pSection;
  int ahead;

  do {
    int pointAhead = (section->Point(*pPoint))->Ahead(pos);

    *pAhead = pointAhead;
    if (pointAhead < 0) {
      goto back;
    }
    (*pPoint)++;
    lastAhead = pointAhead;
    ahead = *pAhead;
  } while (ahead >= 0 && *pPoint < section->m_pointCount);
  if (ahead < 0) {
  back:
    if (--(*pPoint) < 0) {
      if (section->m_segment == -1) {
        found = 1;
        *pPoint = 0;
        *pAhead = 0;
      } else if (deep) {
        TrackSection *neighbour = section->m_prev;
        int point = neighbour->m_pointCount - 1;

        if (FindPointBehind(0, &neighbour, &point, pos, pAhead, pPastEnd)) {
          section = neighbour;
          found = 1;
          *pPoint = point;
        }
      }
    } else {
      *pAhead = lastAhead;
      found = 1;
    }
  } else {
    (*pPoint)--;
    found = 1;
    if (section->m_segment == -1) {
      *pPastEnd = 1;
      section = section->m_next;
      section = section->m_prev;
      *pPoint = section->m_pointCount - 1;
      *pAhead = (section->Point(*pPoint))->Ahead(pos);
    } else if (deep) {
      TrackSection *neighbour = section->m_next;
      int point = 0;
      int savedAhead = *pAhead;

      if (FindPointBehind(0, &neighbour, &point, pos, pAhead, pPastEnd)) {
        section = neighbour;
        *pPoint = point;
      } else {
        *pAhead = savedAhead;
      }
    }
  }
  *pSection = section;
  return found;
}

// Two local statics' guards and the statics, the planes' normals (their
// constructors empty, so only the guards are set). The normals are small data
// (-G1024), so their addresses are one la each (with split addresses the second
// guard's delay slot takes the lui)
extern int gTrackAroundGuard1, gTrackAroundGuard2;
extern Vec4Padded gTrackAroundNormal1, gTrackAroundNormal2;

/* Whether pos lies between two sections from and to: in front of from's start
 * and behind to's, and inside the planes through their front and back points,
 * upright along the sections. */
int TrackPathPoint::Between(Vector3 pos, TrackPathPoint *from,
                            TrackPathPoint *to) {
  Vector3 fromFront, fromBack, toFront, toBack;
  Vector3 frontDir, backDir, frontNormal, backNormal;
  int between = 0;

  if (from->Ahead(&pos) >= 0 && to->Ahead(&pos) < 0) {
    from->Edges(&fromFront, &fromBack);
    to->Edges(&toFront, &toBack);
    {
      Vector3 edge = toFront - fromFront;
      Vector3 cross;
      Vector3 up;
      Vector3 up2;

      frontDir.Set(edge);
      edge.SetDiff(toBack, fromBack);
      backDir.Set(edge);
      frontDir.Normalize();
      backDir.Normalize();
      cross.SetCross(frontDir, *up.SetTo(0, ONE, 0));
      edge.SetShl(cross, 2);
      frontNormal.Set(edge);
      cross.SetCross(backDir, *up2.SetTo(0, ONE, 0));
      edge.SetShl(cross, 2);
      backNormal.Set(edge);
    }
    {
      Plane frontPlane;
      Plane backPlane;

      frontPlane.Init();
      backPlane.Init();
      if (!gTrackAroundGuard1) {
        gTrackAroundGuard1 = 1;
      }
      if (!gTrackAroundGuard2) {
        gTrackAroundGuard2 = 1;
      }
      frontPlane.m_n = &gTrackAroundNormal1;
      frontPlane.Set(&frontNormal, &fromFront);
      if (frontPlane.DistXZ(&pos) <= 0) {
        backPlane.m_n = &gTrackAroundNormal2;
        backPlane.Set(&backNormal, &fromBack);
        between = backPlane.DistXZ(&pos) >= 0;
      }
    }
  }
  return between;
}

// Each row of the identity set in turn: with the three ONEs first, local
// alloc gave the ONE the register the original keeps 0xCDCDCDCD in. The
// 0xCD bytes: a fill (no step yet).
void TrafficCar::Reset() {
  m_pos.SetAll(0);
  m_point = RacePos::UNSET;
  m_lane = RacePos::UNSET;
  m_mat.Identity();
  m_speed = RacePos::UNSET;
  m_dist = RacePos::UNSET;
  m_shift = RacePos::UNSET;
  m_stepEnd = RacePos::UNSET;
  m_stepStart = RacePos::UNSET;
  memset(m_stepTimes, 0xCD, sizeof(m_stepTimes));
  m_step = 0xCDCD;
  m_script = SCRIPT_NONE;
  m_flags = 0;
  m_wave = 0;
  Hide();
}

inline int TrafficCar::EnterLane() {
  if (m_step == STEP_TO_NEXT_LANE) {
    m_lane++;
    return 1;
  }
  return 1;
}

inline void Matrix::SetRotationY(int cosine, int sine) {
  m[1][1] = ONE;
  m[0][1] = m[1][0] = 0;
  m[1][2] = m[2][1] = 0;
  t[0] = t[1] = t[2] = 0;
  // sine stored, then negated in place for m[2][0] after the cosine's stores:
  // the original's one register for sine and -sine (group D49)
  m[0][2] = sine;
  sine = -sine;
  m[2][2] = cosine;
  m[0][0] = cosine;
  m[2][0] = sine;
}

// This times rot through mat, put back in this, mat's translation given a
// register of its own after the rotation and returned, for TrafficCar::Update's
// second product (group D46). A workaround: trans pinned to the original's $s2
// (group D49). Unpinned, it was the block's busiest call-crossing local and
// took $s0, which pushed the sine table and its + 2 to $s1 and $s2 (the
// original's $s0 and $s1); the pin also keeps the copy that CSE otherwise folds
// back into the frame address (an OPAQUE did that before).
inline long *Matrix::PostMultiply(Matrix *rot, Matrix *mat) {
  register long *trans asm("$18");

  Mul(rot, mat);
  ((Vector3 *)rot->t)->RotateGte((Vector3 *)mat->t);
  trans = mat->t;
  *((Vector3 *)trans) += *((Vector3 *)this->t);
  *this = *mat;
  return trans;
}

// The same through mat's translation given as matTrans
inline void Matrix::PostMultiply(Matrix *rot, Matrix *mat, long *matTrans) {
  Mul(rot, mat);
  ((Vector3 *)rot->t)->RotateGte((Vector3 *)matTrans);
  *((Vector3 *)matTrans) += *((Vector3 *)t);
  *this = *mat;
}

/* A car each frame: moved aside when asked (its script restarted, 1 or 2 by its
 * lane), kept while a racer is within reach, its script's steps stepped to now,
 * its lights lit by the step (the indicators blinking), its speed eased toward
 * its lane's (braking lights it), then placed on the track (changing lanes, a
 * point on the next lane too, the position eased between them), shaded by the
 * ground under it, and its matrix built from the direction, tilted by the turn.
 */
// Matched in group D49 (24 aligned to 0): mat.t pinned in PostMultiply,
// SetRotationY's sine negated in place, and the second rotation's sine and
// cosine block locals of their own. Before, group D46: mat.t in a saved
// register and rot.t computed at each use, as the original; &rot through a
// local passed to both products (&mat computed at each call, as the original)
// took it from 77;
// the next point read in a variable of its own, from 90.
void TrafficCar::Update(Traffic *pool, Track *track) {

  if (!(m_flags & FLAG_IN_USE)) {
    return;
  }
  {
    int now = gTimer.m_gameTime;
    int i, newDist, roll, turn, shade;
    Vec4Padded at, dir, unused UNUSED, across, nextDir, up;
    Matrix rot, mat;
    int section;
    int *laneSpeed;

    if (m_flags & FLAG_MOVE_ASIDE) {
      m_flags &= ~FLAG_MOVE_ASIDE;
      if (m_lane - pool->m_firstLane > 0) {
        Start(SCRIPT_TO_LANE_BEFORE, KMH(432), 0, 0, pool, track);
      } else {
        Start(SCRIPT_TO_NEXT_LANE, KMH(432), 0, 0, pool, track);
      }
      {
        int nextStep = s_scriptNext[m_script][m_step];

        m_stepEnd = gTimer.m_gameTime;
        m_step = nextStep;
      }
    }
    if (m_brakeLight) {
      m_brakeLight->m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    if (m_signal2) {
      m_signal2->m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    if (m_signal1) {
      m_signal1->m_flags &= ~Cobjet::FLAG_SHOWN;
    }
    m_body->m_flags |= Cobjet::FLAG_SHOWN;
    for (i = 0; i < pool->m_racerCount; i++) {
      int half = track->m_lapLength >> 1;
      int gap = m_dist - pool->m_racers[i]->m_bike->m_racePos.m_dist;

      while (half < gap) {
        gap -= track->m_lapLength;
      }
      while (gap < -half) {
        gap += track->m_lapLength;
      }

      if (gap < pool->m_reachAhead && pool->m_reachBehind < gap) {
        m_flags &= ~FLAG_OUT_OF_REACH;
      }
    }
    while (m_stepEnd < now) {
      int stepTime;

      if (m_stepEnd == -1) {
        break;
      }
      if (!EnterLane()) {
        break;
      }
      m_stepStart = now;
      stepTime = m_stepTimes[m_step];
      m_stepEnd = stepTime != -1 ? now + stepTime : stepTime;
      m_step = s_scriptNext[m_script][m_step];
      if (m_step == STEP_TO_LANE_BEFORE || m_step == STEP_PULL_IN) {
        m_lane--;
      }
    }
    switch ((u32)m_step) {
    case STEP_CRUISE:
      m_flags &= ~FLAG_MOVED_ASIDE;
      break;
    case STEP_BRAKE:
      if (m_brakeLight) {
        m_brakeLight->m_flags |= Cobjet::FLAG_SHOWN;
      }
      break;
    case STEP_SIGNAL_NEXT:
    case STEP_TO_NEXT_LANE:
    case STEP_IN_NEXT_LANE:
      if (m_signal1) {
        m_signal1->m_flags |= Cobjet::FLAG_SHOWN;
      }
      break;
    case STEP_STOP:
      if (m_brakeLight) {
        m_brakeLight->m_flags |= Cobjet::FLAG_SHOWN;
      }
    case STEP_PULL_IN:
      if (m_signal1) {
        m_signal1->m_flags |= Cobjet::FLAG_SHOWN;
      }
    case STEP_SIGNAL_BEFORE:
    case STEP_TO_LANE_BEFORE:
      if (m_signal2) {
        m_signal2->m_flags |= Cobjet::FLAG_SHOWN;
      }
      break;
    }
    // The indicators blink: off every other 256 ms
    if (now & 0x100) {
      if (m_signal2) {
        m_signal2->m_flags &= ~Cobjet::FLAG_SHOWN;
      }
      if (m_signal1) {
        m_signal1->m_flags &= ~Cobjet::FLAG_SHOWN;
      }
    }
    laneSpeed = Traffic::s_laneSpeed;
    if (m_step == STEP_CRUISE) {
      int target = laneSpeed[m_lane - pool->m_firstLane];
      int speed = m_speed;
      int speedStep =
          (pool->m_dt * METRES_PER_SECOND(7)) >> 12; // 7 m/s a second

      if (target < speed) {
        if (speedStep < speed - target) {
          m_speed = speed - speedStep;
          if (m_brakeLight) {
            m_brakeLight->m_flags |= Cobjet::FLAG_SHOWN;
          }
        } else {
          m_speed = target;
        }
      } else if (speedStep < target - speed) {
        m_speed = speed + speedStep;
      } else {
        m_speed = target;
      }
    } else if (m_step == STEP_STOP) {
      m_speed -= (pool->m_dt * METRES_PER_SECOND(30)) >> 12; // 30 m/s a second
      if (m_speed < 0) {
        m_speed = 0;
      }
    }
    newDist = m_dist;
    newDist += (m_speed * pool->m_dt) >> 12;
    if (newDist < 0) {
      newDist += track->m_lapLength;
    }
    if (track->m_lapLength < newDist) {
      newDist -= track->m_lapLength;
    }
    section = 0;
    track->Seek(m_dist, newDist, &at, &dir, &section, &m_point, m_lane);
    m_dist = newDist;
    switch (m_step) {
    case STEP_TO_NEXT_LANE:
      m_shift = ((now - m_stepStart) << 12) / (m_stepEnd - m_stepStart);
      break;
    case STEP_TO_LANE_BEFORE:
    case STEP_PULL_IN:
      m_shift = ((m_stepEnd - now) << 12) / (m_stepEnd - m_stepStart);
      break;
    default:
      m_shift = 0;
      break;
    }
    m_coll.Move(&at);
    // shaded by the ground's kind (the face's low 3 bits; 6 and 7 darker, their
    // kinds unnamed)
    switch ((u32)m_coll.m_face->m_surface & 7) {
    case 7:
      shade = 0x6A797E;
      break;
    case 6:
      shade = 0x346A7C;
      break;
    default:
      shade = 0x808080;
      break;
    }
    m_body->m_color = shade;
    if (m_signal1) {
      m_signal1->m_color = shade;
    }
    if (m_signal2) {
      m_signal2->m_color = shade;
    }
    if (m_brakeLight) {
      m_brakeLight->m_color = shade;
    }
    roll = 0;
    turn = 0;
    if (m_shift) {
      int sine = rcossin_tbl[(m_shift >> 1) & 0xFFF][0];

      // its roll and turn while changing lanes (tuning)
      roll = (sine * 17) >> 11;
      turn = (sine * 81) >> 12;
      if (m_step == STEP_TO_NEXT_LANE) {
        roll = -roll;
        turn = -turn;
      }
      m_shift = (ONE - rcossin_tbl[(m_shift >> 1) & 0xFFF][1]) >> 1;
      if (m_shift > ONE) {
        m_shift = ONE;
      } else if (m_shift < 0) {
        m_shift = 0;
      }
      track->Seek(m_dist, newDist, &across, &nextDir, &section, &m_point,
                  m_lane + 1);
      across -= at;
      across *= m_shift;
      across >>= 12;
      at += across;
    }
    m_mat.m[0][2] = dir.vx;
    m_mat.m[1][2] = dir.vy;
    m_mat.m[2][2] = dir.vz;
    across.vx = dir.vz;
    across.vy = 0;
    across.vz = -dir.vx;
    across.Normalize();
    m_mat.m[0][0] = across.vx;
    m_mat.m[1][0] = across.vy;
    m_mat.m[2][0] = across.vz;
    up.SetCrossFix(dir, across);
    up.Normalize();
    m_mat.m[0][1] = up.vx;
    m_mat.m[1][1] = up.vy;
    m_mat.m[2][1] = up.vz;
    m_mat.SetTrans(at);
    m_pos.Set(at);
    {
      Cobjet *body = m_body;
      Vector3 *speed = &m_pos;

      body->m_matp->t[0] = speed->vx;
      body->m_matp->t[1] = speed->vy;
      body->m_matp->t[2] = speed->vz;
    }
    if (turn) {
      int cosine = rcossin_tbl[turn & 0xFFF][1];
      int sine = rcossin_tbl[turn & 0xFFF][0];
      long *matTrans;

      // &rot passed to each product, so each inline's rot->t is its own
      // expression and computed at each rotation, as the original (one pointer
      // for both: GCSE kept rot.t in a saved register, one too many for
      // mat.t's); mat.t in a register from the first VecAdd on, as the
      // original's $s2 (group D46, 26 to 24 aligned with cosine read first
      // below)
      rot.SetRotationY(cosine, sine);
      matTrans = m_mat.PostMultiply(&rot, &mat);
      {
        // Locals of their own, not the first rotation's cosine and sine again
        // (group D49, 13 to 0 aligned): with one pseudo for both rotations'
        // cosines the two swapped registers with the sines
        int rollCos = rcossin_tbl[roll & 0xFFF][1];
        int rollSin = rcossin_tbl[roll & 0xFFF][0];

        rot.SetRotationZ(rollCos, rollSin);
      }
      m_mat.PostMultiply(&rot, &mat, matTrans);
    }
  }
}

void TrafficCar::Spawn(Traffic *pool, int pattern, int script, MotoBase *racer,
                       int speed, int index, TrafficCar **prev, int lane,
                       int wave, Track *track) {
  int firstStep;
  int point;

  m_flags &= ~FLAG_MOVED_ASIDE;
  m_wave = wave;
  point = racer->m_racePos.m_pt1;
  m_lane = lane;
  m_shift = 0;
  m_point = point;
  if (script >= SCRIPT_CRUISE &&
      (script < SCRIPT_OVERTAKE || script == SCRIPT_PULL_IN)) {
    m_speed = Traffic::s_laneSpeed[lane - pool->m_firstLane];
  } else {
    m_speed = speed;
  }
  firstStep = s_scriptFirst[script];
  if (!index) {
    m_dist = racer->m_racePos.m_dist + s_scriptDist[script][firstStep] +
             pool->m_spawnAt;
  } else {
    m_dist = prev[index - 1]->m_dist + s_scriptDist[script][firstStep];
  }
  Start(script, racer->m_moveSpeed, index, prev, pool, track);
}

/* A car's script started: the time to each step by the distances and its speed
 * (over the car before it, prev[index - 1]), its first one from now; with prev,
 * placed on the track and given a random colour. */
void TrafficCar::Start(int script, int unused, int index, TrafficCar **prev,
                       Traffic *pool, Track *track) {
  int now = gTimer.m_gameTime;
  int closingSpeed;
  int step, nextStep;

  m_step = s_scriptFirst[script];
  m_script = script;
  m_flags |= FLAG_IN_USE;
  if (!index) {
    closingSpeed = m_speed;
  } else {
    closingSpeed = m_speed - prev[index - 1]->m_speed;
  }
  if (closingSpeed <= 0) {
    closingSpeed = 1;
  }
  step = m_step;
  nextStep = s_scriptNext[script][step];
  if (nextStep != step) {
    int following;
    do {
      following = nextStep;
      int dist = s_scriptDist[script][following] - s_scriptDist[script][step];
      int *times = m_stepTimes;
      nextStep = s_scriptNext[script][following];
      // the entry by reference (times[i] = ... adds the base and the index
      // the other way round)
      int &stepTime = times[step];
      stepTime = dist * SECONDS(1) / closingSpeed;
      step = following;
    } while (nextStep != following);
  }
  m_stepTimes[nextStep] = -1;
  m_stepStart = now;
  m_stepEnd = now + m_stepTimes[m_step];
  if (prev) {
    Track *lapTrack = track;
    Traffic *rng = (Traffic *)pool;
    int atDist = m_dist;
    int section = 0;
    Vector3 at;
    Matrix dirSpace;
    int palette;

    if (atDist < 0) {
      atDist += lapTrack->m_lapLength;
    }
    if (lapTrack->m_lapLength < atDist) {
      atDist -= lapTrack->m_lapLength;
    }
    lapTrack->Seek(atDist, atDist, &at, (Vector3 *)&dirSpace, &section,
                   &m_point, m_lane);
    m_coll.m_lastFace = m_coll.m_face;
    m_coll.m_face = 0;
    m_coll.m_pos.Set(at);
    // the C library's rand, one of its three colours
    rng->m_seed = rng->m_seed * 214013 + 2531011;
    palette = ((rng->m_seed >> 16) & 0x7FFF) % 3;
    m_body->m_palette = palette;
    if (m_signal1) {
      m_signal1->m_palette = palette;
    }
    if (m_signal2) {
      m_signal2->m_palette = palette;
    }
    if (m_brakeLight) {
      m_brakeLight->m_palette = palette;
    }
  }
  m_body->m_flags |= Cobjet::FLAG_SHOWN;
}

// Bit 4 is cleared along with FLAG_SHOWN; what it means for a Cobjet isn't
// known
void TrafficCar::Hide() {
  m_body->m_flags &= ~(Cobjet::FLAG_SHOWN | 4);
  if (m_signal1) {
    m_signal1->m_flags &= ~(Cobjet::FLAG_SHOWN | 4);
  }
  if (m_signal2) {
    m_signal2->m_flags &= ~(Cobjet::FLAG_SHOWN | 4);
  }
  if (m_brakeLight) {
    m_brakeLight->m_flags &= ~(Cobjet::FLAG_SHOWN | 4);
  }
}

void TrafficCar::Brake(int unused) {
  m_step = STEP_STOP;
  m_stepTimes[STEP_STOP] = SECONDS(1);
  m_stepEnd = gTimer.m_gameTime;
}

void Traffic::Reset(Race *race) {
  if (m_enabled) {
    int racing, i, entryIndex;
    RaceEntry *entry, *firstEntry;

    m_seed = 0x12345678; // the seed at each race
    racing = 0;
    m_dt = 0;
    m_unused08 = 1;
    firstEntry = race->m_entries;
    m_pattern = PATTERN_NONE;
    entry = &race->m_entries[Race::MAX_ENTRIES - 1];
    do {
      // The flags' bit 6 read unsigned (srl): this chunk's original has them as
      // a u32
      if (((u32)entry->m_flags >> 6) & 1) {
        racing++;
      }
    } while (entry-- != firstEntry);
    i = 0;
    entryIndex = 0;
    m_racerCount = racing;
    m_wave = 1;
    if (racing) {
      RaceEntry **slot = m_racers;

      do {
        entry = race->EntryAt(entryIndex++);
        if (((u32)entry->m_flags >> 6) & 1) {
          *slot++ = entry;
          i++;
        }
      } while (i != m_racerCount);
    }
    for (i = 0; i < m_carCount; i++) {
      m_cars[i].Reset();
    }
  }
}

/* The pool each frame: its cars marked, one of its racers picked at random and
 * a pattern spawned near it (behind it unless it's fast, or cars behind it are
 * braking), the cars moved, those out of every racer's reach freed. */
void Traffic::Update(Track *track) {
  if (m_enabled && gRace->m_race->m_kind != Race::STATE_COUNTDOWN) {
    int i, racerIndex, behind;
    MotoBase *racer;

    m_dt = (gTimer.m_frameMs << 12) / SECONDS(1);
    for (i = 0; i < m_carCount; i++) {
      m_cars[i].m_flags |= TrafficCar::FLAG_OUT_OF_REACH;
    }
    m_seed = m_seed * 214013 + 2531011;
    racerIndex = ((m_seed >> 16) & 0x7FFF) % m_racerCount;
    racer = (MotoBase *)m_racers[racerIndex]->m_bike;
    behind = 0;
    // behind it when it's slow or going the wrong way (m_bits.m_back)
    if (racer->m_moveSpeed <= s_laneSpeed[0] ||
        (m_racers[racerIndex]->m_flagBytes[0] >> 7)) {
      behind = 1;
    }
    for (i = 0; i < m_racerCount; i++) {
      if (BrakeBehind(m_racers[i], track) && racerIndex == i) {
        behind = 0;
      }
    }
    if (!racer->m_racePos.m_sec1) {
      if (m_pattern == PATTERN_NONE) {
        m_seed = m_seed * 214013 + 2531011;
        m_pattern = ((m_seed >> 16) & 0x7FFF) % PATTERN_COUNT;
      }
      if (Spawn(m_pattern, racer, track, behind)) {
        m_pattern = PATTERN_NONE;
      }
    }
    for (i = 0; i < m_carCount; i++) {
      m_cars[i].Update(this, track);
    }
    for (i = 0; i < m_carCount; i++) {
      if ((m_cars[i].m_flags &
           (TrafficCar::FLAG_IN_USE | TrafficCar::FLAG_OUT_OF_REACH)) ==
          (TrafficCar::FLAG_IN_USE | TrafficCar::FLAG_OUT_OF_REACH)) {
        m_cars[i].m_flags &=
            ~(TrafficCar::FLAG_IN_USE | TrafficCar::FLAG_OUT_OF_REACH);
        m_cars[i].Hide();
      }
    }
  }
}

int Traffic::Spawn(int pattern, MotoBase *racer, Track *track, int behind) {
  int spawned = 0;

  if (m_enabled) {
    int freeCars = FreeCount(pattern);
    int carCount = s_patternCars[pattern];

    if (freeCars >= 2) { // room for a pattern's two cars
      int speedSeed = racer->m_moveSpeed;
      int spanFrom, spanTo, at;

      if (behind) {
        m_spawnAt = m_reachBehind + 0x3C000;
      } else {
        m_spawnAt = m_reachAhead - 0x3C000;
      }
      PatternSpan(pattern, &spanFrom, &spanTo);
      at = racer->m_racePos.m_dist + m_spawnAt;
      spanTo += at;
      spanFrom += at;
      // clear of the racers too, no car skipped, any wave and lane
      if (IsClear(spanFrom, spanTo, track, m_gap, 1, 0, -1, -1)) {
        int lane, i, laneChoices;
        TrafficCar *cars[4];
        int *scriptSpeed;

        {
          int extraLanes = s_patternLanes[pattern] - 1;

          laneChoices = m_laneCount - extraLanes;
        }
        scriptSpeed = TrafficCar::s_scriptSpeed;
        m_seed = (m_seed * 214013 + 2531011) ^ speedSeed;
        lane = abs(m_seed) % laneChoices + m_firstLane;
        for (i = 0; i < carCount; i++) {
          TrafficCar *car = FreeCar(this);
          int *scriptLane;

          cars[i] = car;
          scriptLane = TrafficCar::s_scriptLane;
          car->Spawn(this, pattern, s_patternScripts[pattern][i], racer,
                     scriptSpeed[s_patternScripts[pattern][i]], i, cars,
                     lane + scriptLane[s_patternScripts[pattern][i]], m_wave,
                     track);
        }
        m_wave++;
        spawned = 1;
      }
    }
  }
  return spawned;
}

/* Was chunk_49: the cars and the racers, which reads the tables below
 * (docs/matching/issue-50-langimg-chunk49.md) */

/* A free car picked at random (the C library's rand), the next free one from
 * there. */
TrafficCar *Traffic::FreeCar(Traffic *rng) {
  int count;
  int start;
  int i;
  TrafficCar *cars;

  rng->m_seed = rng->m_seed * 214013 + 2531011;
  start = (rng->m_seed >> 16) & 0x7FFF;
  start = start % m_carCount;
  count = m_carCount;
  cars = m_cars;
  i = start;
  do {
    if ((&cars[i])->m_flags & TrafficCar::FLAG_IN_USE) {
      i++;
      if (i == count) {
        i = 0;
      }
    } else {
      return &cars[i];
    }
  } while (start != i);
  return 0;
}

/* How many cars are free. */
int Traffic::FreeCount(int unused) {
  int i;
  int count = 0;

  for (i = 0; i < m_carCount; i++) {
    if (m_cars[i].m_flags & TrafficCar::FLAG_IN_USE) {
      continue;
    }
    count++;
  }
  return count;
}

/* Each car in use ahead of bike along the track: its velocity passed to
 * MotoBase::Avoid (the AI's steering around what's ahead). */
void Traffic::Avoid(MotoBase *bike, Track *track) {
  int i;

  for (i = 0; i < m_carCount; i++) {
    TrafficCar *car = &m_cars[i];

    if (car->m_flags & TrafficCar::FLAG_IN_USE) {
      int gap = car->m_dist + car->m_maxZ * 2 - bike->m_racePos.m_dist;

      if (gap < 0) {
        gap += track->m_lapLength;
      }
      if (gap >= track->m_lapLength) {
        gap -= track->m_lapLength;
      }
      if (gap > 0) {
        int pushMax = 0x14000;
        Vector3 vel;
        Matrix *mat = &car->m_mat;
        int carSpeed = car->m_speed;

        vel.vx = mat->m[0][2];
        vel.vy = mat->m[1][2];
        vel.vz = mat->m[2][2];
        vel *= carSpeed;
        vel >>= 12;
        bike->Avoid(&car->m_pos, &vel, carSpeed, pushMax, 0, gap);
      }
    }
  }
}

// Each car in use near entry: within its box, it is pushed away; ahead within
// reach, an AI bike stops (MotoAi::BEHAVIOUR_TRAFFIC_STOP). The distances are
// tuning.
void Traffic::Collide(RaceEntry *entry) {
  int reach = 0x19000;
  int i;

  for (i = 0; i < m_carCount; i++) {
    TrafficCar *car = &m_cars[i];

    if (car->m_flags & TrafficCar::FLAG_IN_USE) {
      ModelMesh *mesh = car->m_body->GetModel()->m_mesh;
      Vector3 pos;

      pos.vx = car->m_mat.t[0];
      pos.vy = car->m_mat.t[1];
      pos.vz = car->m_mat.t[2];
      MotoBase *bike = entry->m_bike;
      Vector3 away = bike->m_pos - pos;
      Vector3 local = bike->m_pos - pos;
      Matrix inverse;
      Vector3 refPos, push;
      Matrix *carMat;
      int dist;

      dist = local.Length();
      if (dist < reach) {
        inverse = car->m_mat;
        inverse.Invert();
        inverse.Rotate(&bike->m_pos, &local);
        local += *((Vector3 *)inverse.t);
        carMat = &car->m_mat;
        carMat->Apply(&mesh->m_unusedCentre, &refPos);
        if (!bike->m_human) {
          int minMargin = 0x400;
          int maxMargin = 0x400;
          int closingSpeed, stopDist, stopReach;

          switch (car->m_step) {
          case TrafficCar::STEP_TO_NEXT_LANE:
            minMargin = 0x3000;
            maxMargin = -0x1000;
            break;
          case TrafficCar::STEP_TO_LANE_BEFORE:
            minMargin = -0x1000;
            maxMargin = 0x3000;
            break;
          }
          closingSpeed = bike->m_moveSpeed - car->m_speed;
          stopDist = closingSpeed * 25 / 30 - car->m_minZ;
          stopReach = stopDist < -car->m_minZ ? -car->m_minZ
                      : stopDist > 0x19000    ? 0x19000
                                              : stopDist;
          if (closingSpeed > 0 && local.vz >= -stopReach &&
              local.vz <= car->m_maxZ && local.vx <= car->m_maxX + maxMargin &&
              local.vx >= car->m_minX - minMargin) {
            ((MotoAi *)bike)->m_behaviour =
                MotoAi::BEHAVIOUR_TRAFFIC_STOP; // an AI bike (m_human clear)
          }
        }
        if (local.vx <= car->m_maxX && local.vx >= car->m_minX &&
            local.vz <= car->m_maxZ && local.vz >= car->m_minZ) {
          push.vx = carMat->m[0][2];
          push.vy = carMat->m[1][2];
          push.vz = carMat->m[2][2];
          push *= car->m_speed;
          push >>= 12;
          MulDiv64(away.vx, ONE, dist);
          MulDiv64(away.vy, ONE, dist);
          MulDiv64(away.vz, ONE, dist);
          push += away;
          if (!entry->m_crashing) {
            entry->Bump(&pos, &push, 0);
          }
        }
      }
    }
  }
}

/* A kind's lowest and highest distance along the track, over its sections'
 * points (the sections' count read once: see its declaration; *minDist's
 * constant set before the first section's read, which comes before the store)
 */
void Traffic::PatternSpan(int pattern, int *minDist, int *maxDist) {
  int *scripts;
  int script;
  int base;
  int i;
  int step;

  int largest = 0x7FFFFFFF; // the largest
  scripts = s_patternScripts[pattern];
  script = scripts[0];
  *minDist = largest;
  step = TrafficCar::s_scriptFirst[script];
  base = TrafficCar::s_scriptDist[script][step];
  *maxDist = 0x80000000; // the smallest
  if (*maxDist < base) {
    *maxDist = base;
  }
  if (base < *minDist) {
    *minDist = base;
  }
  for (i = 1; i < s_patternCars[pattern]; i++) {
    int nextStep, dist;

    script = *++scripts;
    step = TrafficCar::s_scriptFirst[script];
    nextStep = TrafficCar::s_scriptNext[script][step];
    do {
      dist = base + TrafficCar::s_scriptDist[script][step];
      if (*maxDist < dist) {
        *maxDist = dist;
      }
      if (dist < *minDist) {
        *minDist = dist;
      }
      step = nextStep;
      nextStep = TrafficCar::s_scriptNext[script][step];
    } while (step != nextStep);
    dist += 0x19000; // room for its car (tuning)
    if (*maxDist < dist) {
      *maxDist = dist;
    }
  }
}

// Whether the stretch from from - margin to to + margin is free of the pool's
// cars (but skip, those of wave skipWave and, unless lane is -1, of other
// lanes)
// and, with racers, of the racers within 0x32000
// Each wrap written out on a variable set twice (a = lo - m; a -= e->m_dist;),
// so loop.c leaves the sums in the loop; the length read again at each use, so
// it hoists those reads to a copy of the first (the original's len in $t2 and
// $t0) and the cars' count with them.
/* Whether the track from lo - m to hi + m is clear (distances wrapped around
 * the lap's length) of the pool's cars but skip, and with racers of every racer
 * within 0x32000; 1 if so. */
int Traffic::IsClear(int from, int to, Track *track, int margin, int racers,
                     TrafficCar *skip, int skipWave, int lane) {
  int half = track->m_lapLength >> 1;
  int i;

  for (i = 0; i < m_carCount; i++) {
    TrafficCar *car = &m_cars[i];

    if (car != skip && car->m_wave != skipWave &&
        (lane == -1 || car->m_lane == lane) &&
        (car->m_flags & TrafficCar::FLAG_IN_USE)) {
      int startGap = from - margin;
      int endGap;

      startGap -= car->m_dist;
      if (half < startGap) {
        startGap -= track->m_lapLength;
      }
      if (startGap < -half) {
        startGap += track->m_lapLength;
      }
      endGap = to + margin;
      endGap -= car->m_dist;
      if (half < endGap) {
        endGap -= track->m_lapLength;
      }
      if (endGap < -half) {
        endGap += track->m_lapLength;
      }

      if (startGap < 0 && endGap > 0) {
        return 0;
      }
    }
  }
  if (racers) {
    for (i = 0; i < m_racerCount; i++) {
      int racerDist = m_racers[i]->m_bike->m_racePos.m_dist;
      int startGap = from - racerDist - 0x32000;
      int endGap;

      if (half < startGap) {
        startGap -= track->m_lapLength;
      }
      if (startGap < -half) {
        startGap += track->m_lapLength;
      }
      endGap = to - racerDist + 0x32000;
      if (half < endGap) {
        endGap -= track->m_lapLength;
      }
      if (endGap < -half) {
        endGap += track->m_lapLength;
      }

      if (endGap > 0 && startGap < 0) {
        return 0;
      }
    }
  }
  return 1;
}

// Point j of section sec into v, and its direction (scaled by line k's offset)
// into d, added to v (TrackGateList::LanePoint)
inline void TrackGateList::PointAndDir(int gate, Vector3 *pos, Vector3 *dir,
                                       int line) {
  {
    int x = m_gates[gate].m_pos.vx;
    int y = m_gates[gate].m_pos.vy;
    int z = m_gates[gate].m_pos.vz;

    pos->vx = x;
    pos->vy = y;
    pos->vz = z;
  }
  dir->vx = rcossin_tbl[(m_gates[gate].m_heading - DEGREES(90)) & 0xFFF][1];
  dir->vy = 0;
  dir->vz = rcossin_tbl[(m_gates[gate].m_heading - DEGREES(90)) & 0xFFF][0];
  *dir *= m_lines[line][gate].m_offset << 9;
  *dir >>= 12;
  *pos += *dir;
}

/* The car nearest ahead of entry moved aside (FLAG_MOVE_ASIDE, once:
 * FLAG_MOVED_ASIDE) when it's cruising, has room around it (0x1E000, of the
 * cars only), w is nearer its lane than any other and it's within m_nearest
 * (w's button 0x100, chunk_38). */
void Traffic::MakeWay(RaceEntry *entry, Track *track) {
  int bestGap;
  TrafficCar *car;

  if (m_enabled && (car = NearestAhead(&bestGap, entry, track)) &&
      car->m_step == TrafficCar::STEP_CRUISE &&
      !(car->m_flags & TrafficCar::FLAG_MOVED_ASIDE) &&
      IsClear(car->m_dist, car->m_dist, track, 0x1E000, 0, car, -1, -1)) {
    MotoBase *bike = entry->m_bike;
    RacePos *racePos = &bike->m_racePos;
    Vector3 *pos = &bike->m_pos;
    Vector3 linePos, lineDir;
    Vector3 *pDir;
    int ownDist;
    int i;

    track->m_lists[racePos->m_sec1].PointAndDir(racePos->m_pt1, &linePos,
                                                &lineDir, car->m_lane);
    pDir = &lineDir;
    pDir->SetDiff(linePos, *((Vector3 *)pos));
    ownDist = pDir->Length();
    for (i = 0; i < m_laneCount; i++) {
      if (i == car->m_lane) {
        continue;
      }
      track->m_lists[racePos->m_sec1].PointAndDir(racePos->m_pt1, &linePos,
                                                  &lineDir, m_firstLane + i);
      {
        // Its own pointer, set once in the loop: hoisted into pd's $s0 while
        // the direction's &d stay sp + 0x38 (pd itself set here, set twice,
        // stayed in the loop)
        Vector3 *pOther = &lineDir;

        pOther->SetDiff(linePos, *((Vector3 *)pos));
        if (pOther->Length() < ownDist) {
          break;
        }
      }
    }
    if (i == m_laneCount && bestGap < m_nearest) {
      car->m_flags |=
          TrafficCar::FLAG_MOVED_ASIDE | TrafficCar::FLAG_MOVE_ASIDE;
    }
  }
}

/* The car in use nearest ahead of entry along the track, its distance in
 * *best. */
TrafficCar *Traffic::NearestAhead(int *best, RaceEntry *entry, Track *track) {
  int i;
  TrafficCar *nearest = 0;
  int lapLength;

  *best = 0x7FFFFFFF;
  lapLength = track->m_lapLength;
  for (i = 0; i < m_carCount; i++) {
    TrafficCar *car = &m_cars[i];

    if (car->m_flags & TrafficCar::FLAG_IN_USE) {
      int gap = car->m_dist;

      gap -= entry->m_bike->m_racePos.m_dist;

      if (gap < 0) {
        gap += lapLength;
      }
      if (gap < *best) {
        nearest = car;
        *best = gap;
      }
    }
  }
  return nearest;
}

int Traffic::BrakeBehind(RaceEntry *entry, Track *track) {
  MotoBase *bike = entry->m_bike;
  int slow = 0;
  int i, count, lapLength, racerDist;
  s8 carIds[24];
  int stopDists[20];
  int gaps[20];

  if (entry->m_crashing || bike->m_moveSpeed <= KMH(108) - 1) {
    slow = 1;
  }
  if (!slow) {
    return 0;
  }
  lapLength = track->m_lapLength;
  racerDist = bike->m_racePos.m_dist;
  count = 0;
  {
    TrafficCar *car = m_cars;

    for (i = 0; i < m_carCount; i++, car++) {
      if (!(car->m_flags & TrafficCar::FLAG_IN_USE)) {
        continue;
      }
      {
        // its stopping distance (STEP_STOP's 30 m/s a second), doubled
        int stopDist =
            MulDiv64(car->m_speed, car->m_speed, METRES_PER_SECOND(30)) << 1;
        int gap = racerDist - car->m_dist;

        if (gap < 0) {
          gap += lapLength;
        }
        if (gap < stopDist + 0xFA000) {
          carIds[count] = i;
          stopDists[count] = stopDist;
          gaps[count] = gap;
          count++;
        }
      }
    }
  }
  {
    int first;

    for (first = 0; first < count - 1; first++) {
      for (i = first + 1; i < count; i++) {
        if (gaps[first] > gaps[i]) {
          int gapSwap = gaps[i];
          s8 idSwap = carIds[i];
          int stopSwap = stopDists[i];

          carIds[i] = carIds[first];
          stopDists[i] = stopDists[first];
          gaps[i] = gaps[first];
          carIds[first] = idSwap;
          stopDists[first] = stopSwap;
          gaps[first] = gapSwap;
        }
      }
    }
  }
  {
    int margin = 0x7000;

    for (i = 0; i < count; margin += 0xA000, i++) {
      if (stopDists[i] >= gaps[i] - margin) {
        (&m_cars[carIds[i]])->Brake(0);
      }
    }
  }
  return count >= 4;
}

/* The AI's tables, this file's .data (0x800C8454). The file is built with
 * -G1024 for cc1 (the Makefile), so each table's address is one la. The
 * scripts' tables are a row of 11 steps per script and the patterns' a row of
 * 4 scripts per pattern: indexed as rows, a script's row is its own sum (as
 * flat tables indexed k * 11 + i, 53 instructions differ) */
int gTrackAroundGuard1 = 0;
int gTrackAroundGuard2 = 0;
const int Traffic::s_patternCars[PATTERN_COUNT] = {1, 1, 1, 2, 2};
int Traffic::s_patternLanes[PATTERN_COUNT] = {1, 2, 2, 2, 2};
int TrafficCar::s_scriptLane[SCRIPT_COUNT] = {0, 1, 0, 0, 0, 1};
int Traffic::s_patternScripts[PATTERN_COUNT][4] = {
    {TrafficCar::SCRIPT_CRUISE, TRAFFIC_NO_SCRIPT, TRAFFIC_NO_SCRIPT,
     TRAFFIC_NO_SCRIPT},
    {TrafficCar::SCRIPT_TO_LANE_BEFORE, TRAFFIC_NO_SCRIPT, TRAFFIC_NO_SCRIPT,
     TRAFFIC_NO_SCRIPT},
    {TrafficCar::SCRIPT_TO_NEXT_LANE, TRAFFIC_NO_SCRIPT, TRAFFIC_NO_SCRIPT,
     TRAFFIC_NO_SCRIPT},
    {TrafficCar::SCRIPT_CRUISE, TrafficCar::SCRIPT_OVERTAKE, TRAFFIC_NO_SCRIPT,
     TRAFFIC_NO_SCRIPT},
    {TrafficCar::SCRIPT_CRUISE, TrafficCar::SCRIPT_BRAKE_OVERTAKE,
     TRAFFIC_NO_SCRIPT, TRAFFIC_NO_SCRIPT}};
int TrafficCar::s_scriptFirst[SCRIPT_COUNT] = {STEP_CRUISE,  STEP_LEAD_IN,
                                               STEP_LEAD_IN, STEP_LEAD_IN,
                                               STEP_BRAKE,   STEP_LEAD_IN};
// Each step's next, by step (0: STEP_CRUISE, where each script ends, its own
// next; or a step the script doesn't take)
int TrafficCar::s_scriptNext[SCRIPT_COUNT][11] = {
    {STEP_CRUISE},
    {0, STEP_SIGNAL_BEFORE, 0, 0, 0, STEP_TO_LANE_BEFORE, 0, 0, 0, 0, 0},
    {0, STEP_SIGNAL_NEXT, STEP_TO_NEXT_LANE, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, STEP_SIGNAL_NEXT, STEP_TO_NEXT_LANE, STEP_IN_NEXT_LANE,
     STEP_SIGNAL_BEFORE, STEP_TO_LANE_BEFORE, 0, 0, 0, 0, 0},
    {0, STEP_BRAKE, STEP_TO_NEXT_LANE, STEP_IN_NEXT_LANE, STEP_SIGNAL_BEFORE,
     STEP_TO_LANE_BEFORE, 0, 0, STEP_SIGNAL_NEXT, 0, 0},
    {0, STEP_PULL_IN, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
// Each step's distance from the script's start (tuning)
int TrafficCar::s_scriptDist[SCRIPT_COUNT][11] = {
    {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
    {0x96000, 0x0, 0x0, 0x0, 0x0, 0x32000, 0x64000, 0x0, 0x0, 0x0, 0x0},
    {0x96000, 0x0, 0x32000, 0x64000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
    {0x2D000, -0x37000, -0x2D000, -0xF000, -0x5000, 0x5000, 0x23000, 0x0, 0x0,
     0x0, 0x0},
    {0x2D000, -0x4B000, -0x28000, -0xF000, -0x5000, 0x5000, 0x23000, 0x0,
     -0x2D000, 0x0, 0x0},
    {0x64000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x32000, 0x0}};
int TrafficCar::s_scriptSpeed[SCRIPT_COUNT] = {0,        KMH(144), KMH(108),
                                               KMH(144), KMH(144), KMH(144)};
int Traffic::s_laneSpeed[4] = {KMH(108), KMH(144), 0, 0};

/* This file's .sbss (0x800CB850; docs/data_map.md, ".bss"): two normals of
 * 16 bytes (a Vector3 and a word), each on 8. */
Vec4Padded gTrackAroundNormal1;
Vec4Padded gTrackAroundNormal2;
